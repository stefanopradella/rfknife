cmake_minimum_required(VERSION 3.20)

project(rfknife LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# === External Dependencies ===
find_package(PkgConfig REQUIRED)
pkg_check_modules(RTLSDR REQUIRED IMPORTED_TARGET librtlsdr)
pkg_check_modules(PORTAUDIO REQUIRED IMPORTED_TARGET portaudio-2.0)

# === SDR Library ===
add_library(sdr_io
    src/sdr/audio_output.cpp
	src/sdr/cu8_file_sink.cpp
    src/sdr/iq_file_source.cpp
	src/sdr/rtl_sdr_source.cpp
)

target_include_directories(sdr_io
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(sdr_io
    PRIVATE
        PkgConfig::RTLSDR
		PkgConfig::PORTAUDIO
)

## === FM Receiver ===
add_library(fmdemod
	src/fmdemod/fm_decoder.cpp
	src/fmdemod/iq_converter.cpp
    src/fmdemod/fm_demodulator.cpp
    src/fmdemod/dc_blocker.cpp
    src/fmdemod/fir_filter.cpp
    src/fmdemod/decimator.cpp
    src/fmdemod/de_emphasis_filter.cpp
)

target_include_directories(fmdemod
	PRIVATE
		${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(fmdemod
	PRIVATE
)

# === RFKnife ===
add_executable(rfknife
	src/app/app_session.cpp
	src/app/app_session_play.cpp
	src/app/app_session_record.cpp
    src/main.cpp
	src/app/program_options.cpp
	src/app/decoder_factory.cpp
	src/app/run_play.cpp
	src/app/live_session.cpp
	src/app/app_session_workers.cpp
	src/app/live_stats.cpp
	src/app/stderr_redirect.cpp
)

target_include_directories(rfknife
	PUBLIC
		${CMAKE_CURRENT_SOURCE_DIR}/include
		${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_link_libraries(rfknife
    PRIVATE
    sdr_io
    fmdemod
    PkgConfig::RTLSDR
	PkgConfig::PORTAUDIO
)


find_package(Curses REQUIRED)

target_sources(rfknife PRIVATE
    src/app/command_history.cpp
    src/app/live_ui.cpp
)

target_include_directories(rfknife PRIVATE
    ${CURSES_INCLUDE_DIRS}
)

target_link_libraries(rfknife PRIVATE
    ${CURSES_LIBRARIES}
)
# === Tests ===

include(CTest)

if(BUILD_TESTING)
    add_executable(fm_decoder_test tests/fm_decoder_test.cpp)
    target_include_directories(fm_decoder_test PRIVATE include)
    target_link_libraries(fm_decoder_test PRIVATE fmdemod)
    add_test(NAME fm_decoder COMMAND fm_decoder_test)

    add_executable(command_history_test
        tests/command_history_test.cpp
        src/app/command_history.cpp
    )
    target_include_directories(command_history_test PRIVATE src)
    add_test(NAME command_history COMMAND command_history_test)
endif()
