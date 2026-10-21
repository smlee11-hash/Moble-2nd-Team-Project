cmake_minimum_required(VERSION 3.20)
project(ic_side_inspection LANGUAGES CXX)

# 실습 폴더 대신 프로젝트 안에 복사한 OpenCV를 사용한다.
if(NOT OpenCV_DIR)
    set(OpenCV_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/opencv")
endif()
find_package(OpenCV REQUIRED COMPONENTS core imgcodecs highgui imgproc videoio dnn)
set(AUTOMATIC_SOURCES
    automatic/yolo_top_inspector.cpp automatic/payload.cpp automatic/inspection_controller.cpp
    automatic/submission.cpp automatic/outbox.cpp automatic/upload_service.cpp
    automatic/http_result_client.cpp automatic/serial_board.cpp automatic/camera_frames.cpp automatic/auto_runner.cpp)

# 검사 실행 파일을 만들고 C++17 표준을 사용한다.
add_executable(inspect_images
    inspect_images.cpp
    side_inspection/app.h
    side_inspection/inspection.cpp
    side_inspection/camera.cpp
    side_inspection/storage.cpp
    side_inspection/image_tools.cpp
    camera_capture/top_capture.h
    camera_capture/top_camera.cpp
    camera_capture/top_delivery.cpp
    ${AUTOMATIC_SOURCES}
)
# Visual Studio에서 폴더별로 소스를 찾아볼 수 있게 정리한다.
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES
    inspect_images.cpp side_inspection/app.h side_inspection/inspection.cpp
    side_inspection/camera.cpp side_inspection/storage.cpp side_inspection/image_tools.cpp
    camera_capture/top_capture.h camera_capture/top_camera.cpp camera_capture/top_delivery.cpp
)
target_compile_features(inspect_images PRIVATE cxx_std_17)
set_target_properties(inspect_images PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    CXX_EXTENSIONS OFF
    VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
)
# Visual Studio에서 실제 실행할 시작 프로젝트를 지정한다.
set_property(DIRECTORY PROPERTY VS_STARTUP_PROJECT inspect_images)
target_include_directories(inspect_images SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS})
target_link_libraries(inspect_images PRIVATE ${OpenCV_LIBS} winhttp ole32 bcrypt)

# 한글 소스 파일을 UTF-8로 읽고 컴파일 경고 수준을 설정한다.
if(MSVC)
    target_compile_options(inspect_images PRIVATE /utf-8 /W4)
endif()

# 빌드 구성에 맞는 OpenCV DLL을 실행 파일 옆에 복사한다.
# 시스템 전체의 PATH를 바꾸지 않아도 프로그램이 라이브러리를 찾도록 한다.
if(WIN32 AND TARGET opencv_world)
    add_custom_command(TARGET inspect_images POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:opencv_world>"
            "$<TARGET_FILE_DIR:inspect_images>"
        VERBATIM
    )
endif()

include(CTest)
if(BUILD_TESTING)
    get_target_property(test_sources inspect_images SOURCES)
    list(REMOVE_ITEM test_sources inspect_images.cpp)
    add_executable(memory_tests tests/memory_tests.cpp ${test_sources})
    target_compile_features(memory_tests PRIVATE cxx_std_17)
    target_include_directories(memory_tests SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(memory_tests PRIVATE ${OpenCV_LIBS} winhttp ole32 bcrypt)
    if(MSVC)
        target_compile_options(memory_tests PRIVATE /utf-8 /W4)
    endif()
    if(WIN32 AND TARGET opencv_world)
        add_custom_command(TARGET memory_tests POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:opencv_world>" "$<TARGET_FILE_DIR:memory_tests>" VERBATIM)
    endif()
    add_test(NAME memory_contract COMMAND memory_tests)
endif()
if(BUILD_TESTING)
    add_executable(upload_tests tests/upload_tests.cpp ${test_sources})
    target_compile_features(upload_tests PRIVATE cxx_std_17)
    target_include_directories(upload_tests SYSTEM PRIVATE ${OpenCV_INCLUDE_DIRS})
    target_link_libraries(upload_tests PRIVATE ${OpenCV_LIBS} winhttp ole32 bcrypt)
    if(MSVC)
        target_compile_options(upload_tests PRIVATE /utf-8 /W4)
    endif()
    if(WIN32 AND TARGET opencv_world)
        add_custom_command(TARGET upload_tests POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "$<TARGET_FILE:opencv_world>" "$<TARGET_FILE_DIR:upload_tests>" VERBATIM)
    endif()
    add_test(NAME upload_contract COMMAND upload_tests)
endif()
