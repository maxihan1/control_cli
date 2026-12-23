# 표준 화면의 맵 둘을 만든다 — Sample 은 비어 있고(화면은 C++ 가 만든다), Second 는 저장된 Actor 둘을 든다
import unreal


def level(name, actors):
    path = '/Game/' + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    if not unreal.EditorLevelLibrary.new_level(path):
        raise RuntimeError(path + ' 를 만들지 못했습니다')
    for cls, label in actors:
        unreal.EditorLevelLibrary.spawn_actor_from_class(cls, unreal.Vector()).set_actor_label(label)
    if not unreal.EditorLevelLibrary.save_current_level():
        raise RuntimeError(path + ' 를 저장하지 못했습니다')


level('Second', [(unreal.load_class(None, '/Script/ControlCliSample.SecondScreen'), 'SecondScreen'), (unreal.TargetPoint, 'SecondSaved')])
level('Sample', [])
unreal.log('make_maps ok')
