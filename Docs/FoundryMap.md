# Foundry 전투장

맵 경로는 /Game/Maps/Lvl_Foundry다. 기존 Lvl_ThirdPerson 맵은 보존한다.

64m x 64m 산업시설 마당을 기준으로 제작했다.

- 남쪽 01 ARRIVAL에서 북쪽을 바라보며 시작한다.
- 중앙 발전 설비가 방향 기준점이며 주위 네 방향이 열려 있다.
- 동서측 전망대는 지상보다 1.4m 높고 완만한 경사로 두 개씩으로 접근한다.
- 중앙과 측면 사이에 긴 사격 통로가 있고, 낮은 콘크리트 엄폐물로 이동 경로를 나눈다.
- 네 구역의 화물 컨테이너는 시야를 차단하며 바깥 순환 경로를 제공한다.
- 콘크리트, 강철, 구리, 발광 패널과 바위·덤불은 프로젝트의 기존 StarterContent 에셋을 활용한다.
- 경계벽, 구역 표지, 따뜻한 태양광으로 공간을 구분한다.
- NavMeshBoundsVolume이 전체 마당과 경사로를 포함한다.

제작 코드 Source/TPSProject/Private/TPSArenaBuilder.cpp를 수정한 뒤 에디터 커맨드렛 TPSSprintAssets -BuildArena로 재생성할 수 있다. 재생성은 Lvl_Foundry의 수동 편집을 덮어쓰므로 수동 수정 후에는 별도 맵으로 저장한다.
