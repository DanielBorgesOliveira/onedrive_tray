find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Test)

add_executable(tst_outputparser tst_outputparser.cpp)
target_link_libraries(tst_outputparser PRIVATE onedrive_tray_core Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tst_outputparser COMMAND tst_outputparser)

add_executable(tst_onedriveprocess tst_onedriveprocess.cpp)
target_link_libraries(tst_onedriveprocess PRIVATE onedrive_tray_core Qt${QT_VERSION_MAJOR}::Test)
add_test(NAME tst_onedriveprocess COMMAND tst_onedriveprocess)
