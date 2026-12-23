// 레벨은 이름을 에셋 목록에서 찾는다(패키징한 앱에도 실린다). 더해 여는 레벨은 이름을 고정해 다시 열어도 @id 가 같다
#include "State.h"

#include "AssetRegistry/IAssetRegistry.h"
#include "ControlCliPrefs.h"
#include "Engine/Console.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Level.h"
#include "Engine/LevelStreamingDynamic.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/WorldSettings.h"
#include "ImageCore.h"
#include "ImageUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/Base64.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/PackageName.h"
#include "Nodes.h"
#include "PlatformFeatures.h"
#include "Props.h"
#include "Records.h"
#include "SaveGameSystem.h"
#include "UObject/ObjectKey.h"
#include "Widgets/SViewport.h"

namespace ControlCli
{
	static const TCHAR* const NoWorld = TEXT("아직 열린 레벨이 없습니다");

	static FString List(TArray<FString> Names)
	{
		const int32 More = Names.Num() - 20;
		if (More > 0) Names.SetNum(20);
		return Names.IsEmpty() ? FString(TEXT("없음")) : FString::Join(Names, TEXT(" · ")) + (More > 0 ? FString::Printf(TEXT(" 외 %d개"), More) : FString());
	}

	// ── 레벨 ──

	struct FOpenLevel
	{
		FObjectKey Key;
		FString Name;
	};

	static TArray<FOpenLevel> Opened;
	static int32 Loads = 0, Unloads = 0;

	// 이름을 바꿔 더한 레벨은 디스크의 이름으로
	static FString NameOfLevel(const ULevelStreaming* S)
	{
		return FPackageName::GetShortName(S->PackageNameToLoad.IsNone() ? S->GetWorldAssetPackageFName() : S->PackageNameToLoad);
	}

	// 바탕 레벨이 먼저다. World Partition 이 자동으로 쪼갠 조각은 빼고, 닫히는 중인 것은 다 치워질 때까지 열린 것으로 둔다
	static TArray<FOpenLevel> OpenNow()
	{
		TArray<FOpenLevel> Out;
		const UWorld* W = GameWorld();
		if (!W || !W->PersistentLevel) return Out;
		Out.Add({ W->PersistentLevel.Get(), FPackageName::GetShortName(W->GetOutermost()->GetName()) });
		for (const ULevelStreaming* S : W->GetStreamingLevels())
		{
			const ULevel* L = S ? S->GetLoadedLevel() : nullptr;
			if (!L || L->IsWorldPartitionRuntimeCell()) continue;
			const bool bClosing = S->GetIsRequestingUnloadAndRemoval() && Opened.ContainsByPredicate([L](const FOpenLevel& O) { return O.Key == FObjectKey(L); });
			if (L->bIsVisible || bClosing) Out.Add({ L, NameOfLevel(S) });
		}
		return Out;
	}

	void TickLevels()
	{
		TArray<FOpenLevel> Now = OpenNow();
		const auto Has = [](const TArray<FOpenLevel>& In, const FOpenLevel& One) { return In.ContainsByPredicate([&One](const FOpenLevel& O) { return O.Key == One.Key; }); };
		for (const FOpenLevel& O : Opened)
		{
			if (Has(Now, O)) continue;
			++Unloads;
			AddEvent(TEXT("scene.unloaded"), { { TEXT("scene"), O.Name } });
		}
		for (int32 i = 0; i < Now.Num(); ++i)
		{
			if (Has(Opened, Now[i])) continue;
			++Loads;
			AddEvent(TEXT("scene.loaded"), { { TEXT("scene"), Now[i].Name }, { TEXT("mode"), i == 0 ? TEXT("single") : TEXT("add") } });
		}
		Opened = MoveTemp(Now);
	}

	FJson Levels()
	{
		TickLevels();
		TArray<TSharedPtr<FJsonValue>> Names;
		for (const FOpenLevel& O : Opened) Names.Add(MakeShared<FJsonValueString>(O.Name));
		FJson R = Ok();
		R->SetStringField(TEXT("active"), Opened.IsEmpty() ? FString() : Opened[0].Name);
		R->SetArrayField(TEXT("loaded"), Names);
		R->SetNumberField(TEXT("loads"), Loads);
		R->SetNumberField(TEXT("unloads"), Unloads);
		return R;
	}

	FString ActiveLevel()
	{
		const TArray<FOpenLevel> Now = OpenNow();
		return Now.IsEmpty() ? FString() : Now[0].Name;
	}

	// 짧은 이름(Shop)이나 전체 이름(/Game/Maps/Shop) → 전체 이름
	static bool PackageOf(const FString& Name, FString& Out, FString& Problem)
	{
		IAssetRegistry& Registry = *IAssetRegistry::Get();
		// 굽지 않은 게임(-game)은 켠 뒤에도 목록을 만드는 중일 수 있다
		if (Registry.IsLoadingAssets()) Registry.WaitForCompletion();
		TArray<FAssetData> Maps;
		Registry.GetAssetsByClass(UWorld::StaticClass()->GetClassPathName(), Maps);
		const FString Want = FPackageName::ObjectPathToPackageName(Name);
		TArray<FString> Found, Known;
		for (const FAssetData& M : Maps)
		{
			const FString Package = M.PackageName.ToString();
			if (Package.Contains(TEXT("/_Generated_/"))) continue;
			if (Package.Equals(Want, ESearchCase::IgnoreCase) || FPackageName::GetShortName(Package).Equals(Want, ESearchCase::IgnoreCase)) Found.Add(Package);
			// 굽지 않은 게임에는 엔진 플러그인의 예제 맵까지 보인다
			if (Package.StartsWith(TEXT("/Game/"))) Known.Add(FPackageName::GetShortName(Package));
		}
		if (Found.Num() == 1)
		{
			Out = Found[0];
			return true;
		}
		if (Found.IsEmpty()) Problem = FString::Printf(TEXT("레벨 %s 이 빌드에 없습니다 — 있는 레벨: %s"), *Name, *List(Known));
		else Problem = FString::Printf(TEXT("레벨 %s 이 %d개입니다 — 전체 이름으로 씁니다: %s"), *Name, Found.Num(), *List(Found));
		return false;
	}

	FJson LoadLevel(const FString& Name, const FString& Mode)
	{
		if (Name.IsEmpty()) return Fail(TEXT("name 이 비었습니다"));
		const bool bAdd = Mode == TEXT("add");
		if (!bAdd && !Mode.IsEmpty() && Mode != TEXT("single")) return Fail(TEXT("mode 는 single · add 중 하나입니다"));
		UWorld* W = GameWorld();
		if (!W) return Fail(NoWorld);
		FString Package, Problem;
		if (!PackageOf(Name, Package, Problem)) return Fail(Problem);
		TickLevels();
		if (bAdd)
		{
			const FString Fixed = FPackageName::GetShortName(Package) + TEXT("_ControlCli");
			ULevelStreamingDynamic::FLoadLevelInstanceParams P(W, Package, FTransform::Identity);
			P.OptionalLevelNameOverride = &Fixed;
			const FName Full(*ULevelStreamingDynamic::GetLevelInstancePackageName(P));
			if (W->GetStreamingLevels().ContainsByPredicate([Full](const ULevelStreaming* S) { return S && S->GetWorldAssetPackageFName() == Full; })) return Fail(FString::Printf(TEXT("%s 은 이미 더해 열려 있습니다"), *Name));
			bool bDone = false;
			ULevelStreamingDynamic::LoadLevelInstance(P, bDone);
			if (!bDone) return Fail(FString::Printf(TEXT("%s 을 열지 못했습니다 — logs 에 이유가 있습니다"), *Name));
		}
		else UGameplayStatics::OpenLevel(W, FName(*Package));
		FJson R = Ok();
		R->SetNumberField(TEXT("loads"), Loads);
		return R;
	}

	FJson UnloadLevel(const FString& Name)
	{
		if (Name.IsEmpty()) return Fail(TEXT("name 이 비었습니다"));
		const UWorld* W = GameWorld();
		if (!W) return Fail(NoWorld);
		TickLevels();
		const FString Short = FPackageName::GetShortName(FPackageName::ObjectPathToPackageName(Name));
		for (ULevelStreaming* S : W->GetStreamingLevels())
		{
			if (!S || !S->GetLoadedLevel() || S->GetIsRequestingUnloadAndRemoval() || !NameOfLevel(S).Equals(Short, ESearchCase::IgnoreCase)) continue;
			S->SetShouldBeVisible(false);
			S->SetShouldBeLoaded(false);
			// 게임이 맵에 적어 둔 레벨은 목록에 남겨 게임이 다시 켤 수 있게 둔다
			if (S->IsA<ULevelStreamingDynamic>()) S->SetIsRequestingUnloadAndRemoval(true);
			FJson R = Ok();
			R->SetNumberField(TEXT("unloads"), Unloads);
			return R;
		}
		if (Opened.Num() > 0 && Opened[0].Name.Equals(Short, ESearchCase::IgnoreCase)) return Fail(FString::Printf(TEXT("%s 은 바탕 레벨이라 닫을 수 없습니다 — scene-load 로 다른 레벨을 엽니다"), *Name));
		return Fail(FString::Printf(TEXT("열린 레벨 중에 %s 이 없습니다"), *Name));
	}

	// ── 시간 배율 ──

	FJson TimeScale()
	{
		const UWorld* W = GameWorld();
		if (!W) return Fail(NoWorld);
		FJson R = Ok();
		R->SetField(TEXT("timeScale"), GetProp(W->GetWorldSettings(), TEXT("TimeDilation"))->TryGetField(TEXT("value")));
		return R;
	}

	FJson SetTimeScale(const FJsonObject& C)
	{
		double Scale;
		if (!C.TryGetNumberField(TEXT("scale"), Scale) || Scale < 0 || Scale > 100) return Fail(TEXT("scale 은 0~100 입니다"));
		const UWorld* W = GameWorld();
		if (!W) return Fail(NoWorld);
		// 엔진 한도는 0.0001~20 이고 넘는 값은 조용히 잘린다
		AWorldSettings* S = W->GetWorldSettings();
		S->MinGlobalTimeDilation = FMath::Min(S->MinGlobalTimeDilation, float(Scale));
		S->MaxGlobalTimeDilation = FMath::Max(S->MaxGlobalTimeDilation, float(Scale));
		S->SetTimeDilation(Scale);
		return TimeScale();
	}

	// ── 저장 값 ──

	static const TCHAR* const OwnSlot = TEXT("ControlCli");

	static TArray<FString> Slots()
	{
		TArray<FString> Out;
		IPlatformFeaturesModule::Get().GetSaveGameSystem()->GetSaveGameNames(Out, 0);
		return Out;
	}

	static USaveGame* Load(const FString& Slot)
	{
		return UGameplayStatics::DoesSaveGameExist(Slot, 0) ? UGameplayStatics::LoadGameFromSlot(Slot, 0) : nullptr;
	}

	static FJson Save(USaveGame* Data, const FString& Slot)
	{
		return UGameplayStatics::SaveGameToSlot(Data, Slot, 0) ? Ok() : Fail(FString::Printf(TEXT("슬롯 %s 에 쓰지 못했습니다"), *Slot));
	}

	// 슬롯/칸 → 슬롯과 칸. 슬롯이 없으면 false
	static bool SplitKey(const FString& Key, FString& Slot, FString& Field)
	{
		return Key.Split(TEXT("/"), &Slot, &Field, ESearchCase::CaseSensitive, ESearchDir::FromEnd);
	}

	static FString BadKey(const FString& Key, const FString& Type)
	{
		if (Key.IsEmpty()) return TEXT("key 가 비었습니다");
		if (Type.IsEmpty() || Type == TEXT("string") || Type == TEXT("int") || Type == TEXT("float")) return {};
		return TEXT("type 은 string · int · float 중 하나입니다");
	}

	FJson PrefGet(const FString& Key, const FString& Type)
	{
		const FString Problem = BadKey(Key, Type);
		if (!Problem.IsEmpty()) return Fail(Problem);
		FString Slot, Field, Text;
		const bool bSlot = SplitKey(Key, Slot, Field);
		USaveGame* Data = Load(bSlot ? Slot : FString(OwnSlot));
		FJson R = Ok();
		if (Data && bSlot)
		{
			const FJson V = GetProp(Data, Field);
			if (!V->GetBoolField(TEXT("ok"))) return V;
			Text = ToText(V->TryGetField(TEXT("value")));
		}
		else
		{
			const UControlCliPrefs* Own = Cast<UControlCliPrefs>(Data);
			const FString* V = Own ? Own->Values.Find(Key) : nullptr;
			R->SetBoolField(TEXT("found"), V != nullptr);
			if (!V) return R;
			Text = *V;
		}
		R->SetBoolField(TEXT("found"), true);
		if (Type == TEXT("int")) R->SetNumberField(TEXT("value"), FCString::Atoi64(*Text));
		else if (Type == TEXT("float")) R->SetNumberField(TEXT("value"), FCString::Atod(*Text));
		else R->SetStringField(TEXT("value"), Text);
		return R;
	}

	FJson PrefSet(const FString& Key, const FString& Text, const FString& Type)
	{
		const FString Problem = BadKey(Key, Type);
		if (!Problem.IsEmpty()) return Fail(Problem);
		if ((Type == TEXT("int") || Type == TEXT("float")) && (!Text.IsNumeric() || (Type == TEXT("int") && Text.Contains(TEXT("."))))) return Fail(FString::Printf(TEXT("\"%s\"은 %s 가 아닙니다"), *Text, *Type));
		FString Slot, Field;
		if (SplitKey(Key, Slot, Field))
		{
			USaveGame* Data = Load(Slot);
			if (!Data) return Fail(FString::Printf(TEXT("저장 슬롯 %s 이 없습니다 — 게임이 한 번 저장한 슬롯만 고칩니다. 있는 슬롯: %s"), *Slot, *List(Slots())));
			const FJson R = SetProp(Data, Field, Text);
			return R->GetBoolField(TEXT("ok")) ? Save(Data, Slot) : R;
		}
		UControlCliPrefs* Own = Cast<UControlCliPrefs>(Load(OwnSlot));
		if (!Own) Own = NewObject<UControlCliPrefs>();
		Own->Values.Add(Key, Text);
		return Save(Own, OwnSlot);
	}

	// 게임이 저장한 칸은 지울 수 없어 클래스 기본값으로 되돌린다
	FJson PrefDelete(const FString& Key)
	{
		if (Key.IsEmpty()) return Fail(TEXT("key 가 비었습니다"));
		FString Slot, Field;
		const bool bSlot = SplitKey(Key, Slot, Field);
		USaveGame* Data = Load(bSlot ? Slot : FString(OwnSlot));
		if (!Data) return Ok();
		if (UControlCliPrefs* Own = Cast<UControlCliPrefs>(Data)) Own->Values.Remove(Key);
		else
		{
			const FProperty* P = FieldOf(Data->GetClass(), Field);
			if (!P) return Fail(FString::Printf(TEXT("슬롯 %s 에 %s 칸이 없습니다"), *Slot, *Field));
			P->CopyCompleteValue_InContainer(Data, Data->GetClass()->GetDefaultObject());
		}
		return Save(Data, bSlot ? Slot : FString(OwnSlot));
	}

	FJson PrefClear()
	{
		for (const FString& S : Slots()) if (!UGameplayStatics::DeleteGameInSlot(S, 0)) return Fail(FString::Printf(TEXT("슬롯 %s 을 지우지 못했습니다"), *S));
		return Ok();
	}

	// ── 스크린샷 ──

	FJson Screenshot(const FString& Format)
	{
		const bool bPng = Format == TEXT("png");
		if (!bPng && !Format.IsEmpty() && Format != TEXT("jpg")) return Fail(TEXT("format 은 jpg · png 중 하나입니다"));
		const TSharedPtr<SViewport> View = GEngine->GameViewport ? GEngine->GameViewport->GetGameViewportWidget() : nullptr;
		TArray<FColor> Pixels;
		FIntVector Size;
		if (!View || !FSlateApplication::Get().TakeScreenshot(View.ToSharedRef(), Pixels, Size)) return Fail(TEXT("화면을 찍지 못했습니다 — 그리는 창이 없습니다(-nullrhi 로 띄웠거나 창을 최소화함)"));
		for (FColor& P : Pixels) P.A = 255;
		TArray64<uint8> File;
		const TCHAR* Kind = bPng ? TEXT("png") : TEXT("jpg");
		if (!FImageUtils::CompressImage(File, Kind, FImageView(Pixels.GetData(), Size.X, Size.Y), bPng ? 0 : 80)) return Fail(FString::Printf(TEXT("화면을 %s 로 바꾸지 못했습니다"), Kind));
		FJson R = Ok();
		R->SetStringField(Kind, FBase64::Encode(File.GetData(), uint32(File.Num())));
		return R;
	}

	// ── 콘솔 명령 ──

	// 명령이 도는 동안 게임 스레드에서 찍힌 로그
	struct FHeard : FOutputDevice
	{
		TArray<FString> Lines;

		FHeard() { GLog->AddOutputDevice(this); }
		virtual ~FHeard() { GLog->RemoveOutputDevice(this); }
		virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type, const FName&) override
		{
			TArray<FString> Many;
			if (IsInGameThread()) FString(Text).ParseIntoArrayLines(Many);
			Lines.Append(Many);
		}
		virtual bool CanBeUsedOnAnyThread() const override { return true; }
		virtual bool CanBeUsedOnMultipleThreads() const override { return true; }
	};

	FJson Console(const FString& Command)
	{
		if (Command.TrimStartAndEnd().IsEmpty()) return Fail(TEXT("command 가 비었습니다"));
		const UWorld* W = GameWorld();
		APlayerController* PC = W ? W->GetFirstPlayerController() : nullptr;
		if (!PC) return Fail(NoWorld);
		// 치트가 ClientMessage 로 답하는 글은 로그에 없고 콘솔 창에만 쌓인다. 손으로 친 것처럼 명령 줄을 먼저 적어 두고 그 뒤를 읽는다.
		// 콘솔 창은 줄마다 나눠 담으니 명령이 여러 줄이어도 한 줄로 적는다
		UConsole* Window = GEngine->GameViewport ? GEngine->GameViewport->ViewportConsole : nullptr;
		const FString Typed = FString::Printf(TEXT(">>> %s <<<"), *Command.Replace(TEXT("\n"), TEXT(" | ")));
		if (Window) Window->OutputText(Typed);
		FHeard Heard;
		TArray<FString> Printed, Unknown;
		PC->ConsoleCommand(Command, false).ParseIntoArrayLines(Printed);
		for (FString& L : Printed) if (L.RemoveFromStart(TEXT("Command not recognized: "))) Unknown.Add(L);
		if (Unknown.Num() > 0) return Fail(FString::Printf(TEXT("콘솔 명령이 없습니다: %s"), *FString::Join(Unknown, TEXT(" | "))));
		// 넘쳐서 명령 줄까지 밀려났으면 남은 것이 모두 이번 것이다. 로그에도 찍힌 줄은 하나씩 짝지어 뺀다
		TArray<FString> Logged = Heard.Lines;
		if (Window) for (int32 i = Window->Scrollback.FindLast(Typed) + 1; i < Window->Scrollback.Num(); ++i) if (Logged.RemoveSingle(Window->Scrollback[i]) == 0) Heard.Lines.Add(Window->Scrollback[i]);
		FJson R = Ok();
		R->SetStringField(TEXT("output"), Mask(FString::Join(Heard.Lines, TEXT("\n"))));
		return R;
	}
}
