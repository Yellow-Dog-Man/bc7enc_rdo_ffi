cmake_minimum_required(VERSION 4.0)

project(bc7enc)

option(BUILD_X64 "build 64-bit" TRUE)
option(SUPPORT_BC7E "support BC7E (requires ispc)" FALSE)

message("Initial BUILD_X64=${BUILD_X64}")
message("Initial CMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}")
message("Initial SUPPORT_BC7E=${SUPPORT_BC7E}")

if( NOT CMAKE_BUILD_TYPE )
  set( CMAKE_BUILD_TYPE Release )
endif( NOT CMAKE_BUILD_TYPE )

message( ${PROJECT_NAME} " build type: " ${CMAKE_BUILD_TYPE} )

if (BUILD_X64)
	message("Building 64-bit")
else()
	message("Building 32-bit")
endif(BUILD_X64)

if (NOT MSVC)
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -fopenmp")
	set(CMAKE_C_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} -g -fopenmp")

	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -fopenmp")
	set(CMAKE_C_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -fopenmp")
else()
	set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /openmp /W4")
	set(CMAKE_C_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} /openmp /W4")

	set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /openmp /W4")
	set(CMAKE_C_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} /openmp /W4")
endif()

# common object file suffix for msvc vs *nix
if (NOT MSVC)
	set(OBJECT_SUFFIX "o")
else()
	set(OBJECT_SUFFIX "obj")
endif()

# BC7E support
if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64|ARM64)$")
	# a single ISPC target only emits the un-suffixed object
	set (BC7E_ISPC_TARGETS neon-i32x4)
	set (BC7E_SRC_LIST ${CMAKE_SOURCE_DIR}/bc7e.${OBJECT_SUFFIX})
else()
	set (BC7E_ISPC_TARGETS sse2,sse4,avx,avx2)
	set (BC7E_SRC_LIST
		${CMAKE_SOURCE_DIR}/bc7e.${OBJECT_SUFFIX}
		${CMAKE_SOURCE_DIR}/bc7e_avx.${OBJECT_SUFFIX}
		${CMAKE_SOURCE_DIR}/bc7e_sse2.${OBJECT_SUFFIX}
		${CMAKE_SOURCE_DIR}/bc7e_sse4.${OBJECT_SUFFIX}
		${CMAKE_SOURCE_DIR}/bc7e_avx2.${OBJECT_SUFFIX}
	)
endif()
set(ISPC "ispc" CACHE STRING "Command to run for ISPC")
if (SUPPORT_BC7E)
	add_custom_command(OUTPUT ${BC7E_SRC_LIST}
		COMMAND ${ISPC} -g -O2 ${CMAKE_SOURCE_DIR}/bc7e.ispc -o ${CMAKE_SOURCE_DIR}/bc7e.${OBJECT_SUFFIX} -h ${CMAKE_SOURCE_DIR}/bc7e_ispc.h --target=${BC7E_ISPC_TARGETS} --opt=fast-math --opt=disable-assertions --pic
			DEPENDS bc7e.ispc
	)
endif()

# -fno-strict-aliasing shouldn't be necessary, it's here because that is what MSVC uses by default and that's what I've tested with the most.
if (NOT MSVC)
	set(GCC_COMPILE_FLAGS "-fno-strict-aliasing -Wall -Wextra")
	if (NOT BUILD_X64)
		set(GCC_COMPILE_FLAGS "${GCC_COMPILE_FLAGS} -m32")
	endif()
endif()

# BC7E preprocessor
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} ${GCC_COMPILE_FLAGS}")
if (SUPPORT_BC7E)
	set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DSUPPORT_BC7E=1")
endif()

# misc C/XX flags
set(CMAKE_C_FLAGS  "${CMAKE_C_FLAGS} ${GCC_COMPILE_FLAGS}")
set(CMAKE_C_FLAGS_RELEASE  "${CMAKE_C_FLAGS_RELEASE} ${GCC_COMPILE_FLAGS}")
set(CMAKE_C_FLAGS_DEBUG "${CMAKE_C_FLAGS_DEBUG} ${GCC_COMPILE_FLAGS} -D_DEBUG")
set(CMAKE_CXX_FLAGS_RELEASE  "${CMAKE_CXX_FLAGS_RELEASE} ${GCC_COMPILE_FLAGS}")
set(CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG} ${GCC_COMPILE_FLAGS} -D_DEBUG")

# "common" source list for library and CLI
set (BC7ENC_SRC_LIST ${COMMON_SRC_LIST}
	bc7enc.cpp
	bc7enc.h
	bc7decomp.cpp
	bc7decomp_ref.cpp
	bc7decomp.h
	rgbcx.cpp
	rgbcx.h
	rgbcx_table4.h
	rgbcx_table4_small.h
	miniz.h
	dds_defs.h
	ert.cpp
	ert.h
	rdo_bc_encoder.cpp
	rdo_bc_encoder.h
	utils.cpp
	utils.h
)

# CLI-only sources
set (BC7ENC_CLI_SRCS lodepng.cpp lodepng.h test.cpp)

# Lib-only sources
set (BC7ENC_LIB_SRCS ffi.cpp)

if (SUPPORT_BC7E)
		add_executable(bc7enc_exe ${BC7ENC_SRC_LIST} ${BC7E_SRC_LIST} ${BC7ENC_CLI_SRCS})
		add_library(bc7enc SHARED ${BC7ENC_SRC_LIST} ${BC7E_SRC_LIST} ${BC7ENC_LIB_SRCS})
else()
		add_executable(bc7enc_exe ${BC7ENC_SRC_LIST} ${BC7ENC_CLI_SRCS})
		add_library(bc7enc SHARED ${BC7ENC_SRC_LIST} ${BC7ENC_LIB_SRCS})
endif()

# dont't conflict names
set_property(TARGET bc7enc_exe PROPERTY OUTPUT_NAME bc7enc)
