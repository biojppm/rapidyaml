function(_ryml_runcmd)
    message(STATUS "Running command: ${ARGN}")
    execute_process(COMMAND ${ARGN} RESULT_VARIABLE retval)
    if(NOT (${retval} EQUAL 0))
        message(FATAL_ERROR "Command failed with exit status ${retval}: ${ARGN}")
    endif()
endfunction()

function(_ryml_remove_flags input output)
    set(out "${${input}}")
    foreach(flag ${ARGN})
        string(REPLACE "${flag}" "" out "${out}")
    endforeach()
    set(${output} ${out} PARENT_SCOPE)
endfunction()

function(ryml_import_gtest)
    _c4_handle_args(_ARGS ${ARGN}
        _ARGS0
          PREFER_RELEASE
        _ARGS1
        _ARGSN
    )
    # choose version
    set(gtestversion 1.17.0)
    set(gtesttag v${gtestversion})
    # required: fall back when using c++11
    if(CMAKE_CXX_STANDARD VERSION_LESS_EQUAL 11)
        set(gtestversion 1.12.1)
        set(gtesttag release-${gtestversion})
    # required: fall back when using c++14
    elseif(CMAKE_CXX_STANDARD VERSION_LESS_EQUAL 14)
        # note: gtest claims v1.16.0 supports c++14, but
        # that's not the case. The latest version that we have
        # seen working with c++14 is this one:
        set(gtestversion 1.14.0)
        set(gtesttag v${gtestversion})
    endif()
    set(gtest_name_ gtest-${gtestversion})
    # gcc-4.x workarounds
    if((CMAKE_CXX_COMPILER_ID STREQUAL "GNU"))
        if(CMAKE_CXX_COMPILER_VERSION VERSION_LESS 5.0)
            set(gcc4_x TRUE)
            set(gtest_name_ "${gtest_name_}-gcc4.x") # because we're going to patch it
            set(gtest_patch_ "${_c4_project_dir}/compat/gtest_gcc-4.8.patch")
        endif()
    endif()
    # download the project
    set(gtest_src_dir_ ${CMAKE_CURRENT_BINARY_DIR}/ext/gtest) # candidate, changed on the next call
    c4_download_remote_proj(${gtest_name_} gtest_src_dir_
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG ${gtesttag} GIT_SHALLOW ON)
    if(NOT EXISTS "${gtest_src_dir_}/CMakeLists.txt")
        c4_err("gtest not found: ${gtest_src_dir_}/CMakeLists.txt")
    endif()
    # apply the patch
    if(gtest_patch_)
        apply_patch("${gtest_patch_}" "${gtest_src_dir_}" "${gtest_src_dir_}/.gtest_gcc-patched")
    endif()
    # compile options:
    set(gtest_priv_flags_)
    set(gtest_publ_flags_)
    macro(add_flags_ which)
        set(gtest_${which}_flags_ "${gtest_${which}_flags_} ${ARGN}")
    endmacro()
    if((CMAKE_CXX_COMPILER_ID STREQUAL "GNU"))
        if(gcc4_x) # gcc-4.x workarounds
            add_flags_(publ "-std=c++11 -include ${_c4_project_dir}/compat/c4/gcc-4.8.hpp")
        endif()
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
        if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 13)
            add_flags_(priv "-Wno-reserved-identifier")
        endif()
        if(CMAKE_CXX_COMPILER_VERSION VERSION_GREATER_EQUAL 21)
            add_flags_(priv "-Wno-character-conversion")
        endif()
    endif()
    if(NOT MSVC)
        if(_PREFER_RELEASE)
            if(NOT WIN32)
                set(_BUILD_TYPE Release)
            else()
                if((CMAKE_BUILD_TYPE STREQUAL "Debug") OR (CMAKE_BUILD_TYPE STREQUAL "RelWithDebInfo"))
                    set(_BUILD_TYPE ${CMAKE_BUILD_TYPE})
                endif()
            endif()
        endif()
    endif()
    if(NOT _BUILD_TYPE)
        c4_log("compiling gtest as subproject...")
        c4_add_subproj(${gtest_name_}
            "${gtest_src_dir_}"
            "${CMAKE_CURRENT_BINARY_DIR}/ext/gtest.build"
            OVERRIDE
                BUILD_GTEST ON
                BUILD_GMOCK OFF
                gtest_force_shared_crt ON
                gtest_build_samples OFF
                gtest_build_tests OFF
            EXCLUDE_FROM_ALL
            SET_FOLDER_TARGETS ext gtest gtest_main)
        separate_arguments(gtest_priv_flags_ UNIX_COMMAND ${gtest_priv_flags_})
        separate_arguments(gtest_publ_flags_ UNIX_COMMAND ${gtest_publ_flags_})
        target_compile_options(gtest PRIVATE ${gtest_priv_flags_})
        target_compile_options(gtest PUBLIC ${gtest_publ_flags_})
    else()
        set(gtest_overrides_
            -DBUILD_GTEST=ON
            -DBUILD_GMOCK=OFF
            -Dgtest_force_shared_crt=ON
            -Dgtest_build_samples=OFF
            -Dgtest_build_tests=OFF
        )
        # we're going to use different compilation options for gtest,
        # so in order to avoid to avoid spilling those options to
        # ryml's tests, we need to compile gtest as an external
        # project.
        c4_log("compiling gtest as external project...")
        set(gtest_build_ ${CMAKE_CURRENT_BINARY_DIR}/ext/gtest.build)  # build dir
        set(gtest_inst_ ${CMAKE_CURRENT_BINARY_DIR}/ext/gtest.install) # install dir
        if(EXISTS ${gtest_inst_})
            c4_log("gtest already installed in ${_BUILD_TYPE}: ${gtest_inst_}")
        else()
            c4_log("compiling gtest in ${_BUILD_TYPE}: ${gtest_inst_}")
            string(TOUPPER "${_BUILD_TYPE}" UBUILD_TYPE)
            # ensure bitness is the same
            if(NOT CMAKE_TOOLCHAIN_FILE)
                if((CMAKE_CXX_COMPILER_ID STREQUAL "GNU") OR ((CMAKE_CXX_COMPILER_ID STREQUAL "Clang")))
                    if(CMAKE_SIZEOF_VOID_P STREQUAL "4" )
                        add_flags_(priv "-m32")
                    elseif(CMAKE_SIZEOF_VOID_P STREQUAL "8" )
                        add_flags_(priv "-m64")
                    endif()
                endif()
            endif()
            # don't put debug info in gtest
            if((_BUILD_TYPE STREQUAL "Debug") OR (_BUILD_TYPE STREQUAL "RelWithDebInfo"))
                if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
                    add_flags_(priv "-Os")
                endif()
                if((CMAKE_CXX_COMPILER_ID STREQUAL "GNU") OR (CMAKE_CXX_COMPILER_ID STREQUAL "Clang"))
                    add_flags_(priv "-g0")
                    _ryml_remove_flags(CMAKE_CXX_FLAGS_${UBUILD_TYPE} cxxflags_bt_ -g -g1 -g2 -g3 "-Xclang codeview")
                    _ryml_remove_flags(CMAKE_C_FLAGS_${UBUILD_TYPE} cflags_bt_     -g -g1 -g2 -g3 "-Xclang codeview")
                elseif(MSVC)
                    add_flags_(priv "/DEBUG:NONE")
                endif()
            endif()
            # set up the gtest compilation from this environment
            set(forward_opts_)
            macro(maybe_add_opt_ optname)
                if(NOT "${${optname}}" STREQUAL "")
                    list(APPEND forward_opts_ "-D${optname}=${${optname}}")
                endif()
            endmacro()
            maybe_add_opt_(CMAKE_CXX_COMPILER)
            maybe_add_opt_(CMAKE_C_COMPILER)
            maybe_add_opt_(CMAKE_TOOLCHAIN_FILE)
            maybe_add_opt_(CMAKE_GENERATOR)
            maybe_add_opt_(CMAKE_GENERATOR_PLATFORM)
            maybe_add_opt_(CMAKE_GENERATOR_TOOLSET)
            maybe_add_opt_(CMAKE_CXX_STANDARD)
            maybe_add_opt_(CMAKE_C_STANDARD)
            maybe_add_opt_(CMAKE_LINKER_FLAGS)
            maybe_add_opt_(CMAKE_LINKER_FLAGS_${UBUILD_TYPE})
            maybe_add_opt_(BUILD_SHARED_LIBS)
            # configure, build, install
            _ryml_runcmd(${CMAKE_COMMAND} -S ${gtest_src_dir_}
                -B ${gtest_build_}
                ${gtest_overrides_}
                "-DCMAKE_INSTALL_PREFIX=${gtest_inst_}"
                "-DCMAKE_BUILD_TYPE=${_BUILD_TYPE}"
                "-DCMAKE_CXX_FLAGS=${gtest_priv_flags_} ${gtest_publ_flags_}"
                "-DCMAKE_C_FLAGS=${gtest_priv_flags_} ${gtest_publ_flags_}"
                "-DCMAKE_CXX_FLAGS_${UBUILD_TYPE}=${cxxflags_bt_}"
                "-DCMAKE_C_FLAGS_${UBUILD_TYPE}=${cflags_bt_}"
                ${forward_opts_}
            )
            _ryml_runcmd(${CMAKE_COMMAND} --build ${gtest_build_} --config ${_BUILD_TYPE} --parallel --verbose)
            _ryml_runcmd(${CMAKE_COMMAND} --install ${gtest_build_} --config ${_BUILD_TYPE})
        endif(EXISTS ${gtest_inst_})
        # now have cmake find the exact gtest that we built above
        find_package(GTest REQUIRED CONFIG NO_MODULE
            PATHS "${gtest_inst_}"
            PATH_SUFFIXES lib lib/cmake lib/cmake/GTest
            CMAKE_FIND_ROOT_PATH_BOTH # important for cross-compiling; otherwise only the toolchain is searched
            NO_DEFAULT_PATH NO_CMAKE_SYSTEM_PATH)
        # and finally, define the imported target
        add_library(gtest INTERFACE)
        set_target_properties(gtest PROPERTIES
            INTERFACE_LINK_LIBRARIES GTest::gtest
            INTERFACE_COMPILE_OPTIONS "${gtest_public_flags_}"
        )
        # copy the dll if required
        if(WIN32 AND BUILD_SHARED_LIBS)
            get_target_property(gtestdll GTest::gtest LOCATION)
            _ryml_runcmd(${CMAKE_COMMAND} -E copy_if_different ${gtestdll} ${CMAKE_CURRENT_BINARY_DIR})
        endif()
    endif()
endfunction()
