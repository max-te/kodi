set(SOURCES TestGUIWindowMusicNav.cpp
            TestMusicDatabase.cpp
            TestMusicFileItemClassify.cpp
            TestMusicInfoTag.cpp)

if(TARGET ${APP_NAME_LC}::MicroHttpd)
  list(APPEND SOURCES TestMusicEmbeddedImageFileLoader.cpp)
endif()

core_add_test_library(music_test)
