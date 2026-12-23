cmake_minimum_required(VERSION 3.25)

# Checks the blobs in MU_SHADER_BLOB_DIR. Included by the build without one, it only lists them (MU_SHADER_STAGE_NAMES,
# MU_SHADER_VARIANTS, MU_SHADER_BLOB_NAMES, MU_SHADER_NO_CLIP_DISTANCE_BLOB_NAMES). Optional: the folder of the SPIR-V
# without clip distances (MU_SHADER_NO_CLIP_DISTANCE_BLOB_DIR, by default MU_SHADER_BLOB_DIR's no_clip_distance), and
# MU_SHADER_STAGED_WITHOUT_CLIP_DISTANCE for a target that stages those under the shaders' own names.
if(NOT DEFINED MU_SHADER_BLOB_DIR OR MU_SHADER_BLOB_DIR STREQUAL "")
    if(CMAKE_SCRIPT_MODE_FILE)
        message(FATAL_ERROR "MU_SHADER_BLOB_DIR is required")
    endif()
    set(mu_shader_blobs_list_only TRUE)
elseif(NOT IS_DIRECTORY "${MU_SHADER_BLOB_DIR}")
    message(FATAL_ERROR "Shader blob directory does not exist: ${MU_SHADER_BLOB_DIR}")
endif()

set(MU_SHADER_STAGE_NAMES
    basic_textured.vert
    basic_textured.frag
    basic_textured_fog.frag
    basic_colored.vert
    basic_colored.frag
    skinned_textured.vert
    skinned_weighted.vert
    skinned_shadow.vert
    skinned_weighted_shadow.vert
    skinned_lit.frag
    world_lit.vert
    world_lit.frag
    shadow_mask.frag
    shadow_volume.vert
    post_fullscreen.vert
    post_bloom_down.frag
    post_bloom_up.frag
    post_composite.frag
    post_ao.frag
    post_ao_blur.frag
    post_ao_upsample.frag
    post_fxaa.frag
    post_fsr_easu.frag
    post_fsr_rcas.frag
    sun_depth.frag
    ui_model_resolve.frag
    ui_model_coverage.frag
)
# Each "<variant>|<shader>|<variant folder>" (ShaderVariants.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/ShaderVariants.cmake")
mu_shader_variants(MU_SHADER_VARIANTS "${CMAKE_CURRENT_LIST_DIR}/../src/shaders" ${MU_SHADER_STAGE_NAMES})
set(MU_SHADER_BLOB_FORMATS spv msl dxil)
set(MU_SHADER_BLOB_NAMES)
block(SCOPE_FOR VARIABLES)
    set(variant_stage_names)
    foreach(shader_variant IN LISTS MU_SHADER_VARIANTS)
        string(REPLACE "|" ";" variant_fields "${shader_variant}")
        list(GET variant_fields 0 variant_stage)
        list(APPEND variant_stage_names "${variant_stage}")
    endforeach()
    foreach(shader_stage IN LISTS MU_SHADER_STAGE_NAMES variant_stage_names)
        foreach(format IN LISTS MU_SHADER_BLOB_FORMATS)
            list(APPEND MU_SHADER_BLOB_NAMES "${shader_stage}.${format}")
        endforeach()
    endforeach()
    set(MU_SHADER_BLOB_NAMES "${MU_SHADER_BLOB_NAMES}" PARENT_SCOPE)
endblock()

# The shaders that write SV_ClipDistance (the vertex shaders' near-plane clip, basic_textured.vert.hlsl), each also
# compiled to SPIR-V with MU_NO_CLIP_DISTANCE defined: Android ships those (many phone GPUs lack Vulkan's
# shaderClipDistance), checked in under compiled/<MU_SHADER_NO_CLIP_DISTANCE_DIR_NAME>/ with the shader's own name.
set(MU_SHADER_NO_CLIP_DISTANCE_DIR_NAME "no_clip_distance")
set(MU_SHADER_NO_CLIP_DISTANCE_STAGE_NAMES)
block(SCOPE_FOR VARIABLES PROPAGATE MU_SHADER_NO_CLIP_DISTANCE_STAGE_NAMES)
    set(shader_dir "${CMAKE_CURRENT_LIST_DIR}/../src/shaders")
    set(shaders)
    foreach(shader_stage IN LISTS MU_SHADER_STAGE_NAMES)
        list(APPEND shaders "${shader_stage}|${shader_stage}|")
    endforeach()
    list(APPEND shaders ${MU_SHADER_VARIANTS})
    foreach(shader IN LISTS shaders)
        string(REPLACE "|" ";" shader_fields "${shader}")
        list(GET shader_fields 0 output_stage)
        list(GET shader_fields 1 source_stage)
        list(GET shader_fields 2 variant_dir)
        mu_shader_include_files(shader_files "${shader_dir}/${source_stage}.hlsl" ${variant_dir} "${shader_dir}/roles")
        foreach(shader_file IN ITEMS "${shader_dir}/${source_stage}.hlsl" ${shader_files})
            file(READ "${shader_file}" shader_source)
            if(shader_source MATCHES "SV_ClipDistance")
                list(APPEND MU_SHADER_NO_CLIP_DISTANCE_STAGE_NAMES "${output_stage}")
                break()
            endif()
        endforeach()
    endforeach()
endblock()
list(TRANSFORM MU_SHADER_NO_CLIP_DISTANCE_STAGE_NAMES APPEND ".spv"
    OUTPUT_VARIABLE MU_SHADER_NO_CLIP_DISTANCE_BLOB_NAMES)

# Sets `output_variable` to whether the SPIR-V module at `path` declares the ClipDistance capability. Capabilities
# are a module's first instructions, after its five header words.
function(mu_spirv_declares_clip_distance output_variable path)
    set(op_capability "11000200") # OpCapability, two words long, as little-endian hex
    set(clip_distance "20000000") # Capability ClipDistance (32)
    file(READ "${path}" module HEX)
    string(LENGTH "${module}" module_length)
    set(position 40)
    set(declares FALSE)
    while(position LESS module_length)
        string(SUBSTRING "${module}" ${position} 8 word)
        if(NOT word STREQUAL op_capability)
            break()
        endif()
        math(EXPR operand_position "${position} + 8")
        string(SUBSTRING "${module}" ${operand_position} 8 capability)
        if(capability STREQUAL clip_distance)
            set(declares TRUE)
            break()
        endif()
        math(EXPR position "${position} + 16")
    endwhile()
    set(${output_variable} ${declares} PARENT_SCOPE)
endfunction()

if(mu_shader_blobs_list_only)
    unset(mu_shader_blobs_list_only)
    return()
endif()

block(SCOPE_FOR VARIABLES)
    set(shader_blob_errors)
    foreach(blob_name IN LISTS MU_SHADER_BLOB_NAMES)
        set(blob_path "${MU_SHADER_BLOB_DIR}/${blob_name}")
        if(IS_SYMLINK "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: symbolic link is not allowed")
            continue()
        endif()
        if(IS_DIRECTORY "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: directory is not allowed")
            continue()
        endif()
        if(NOT EXISTS "${blob_path}")
            list(APPEND shader_blob_errors "${blob_name}: missing file")
            continue()
        endif()

        file(SIZE "${blob_path}" blob_size)
        if(blob_size EQUAL 0)
            list(APPEND shader_blob_errors "${blob_name}: empty file")
            continue()
        endif()

        if(blob_name MATCHES "\\.spv$")
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "03022307")
                list(APPEND shader_blob_errors "${blob_name}: invalid SPIR-V header ${blob_header}")
            endif()
        elseif(blob_name MATCHES "\\.dxil$")
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "44584243")
                list(APPEND shader_blob_errors "${blob_name}: invalid DXIL header ${blob_header}")
            endif()
        else()
            file(READ "${blob_path}" blob_contents)
            string(FIND "${blob_contents}" " main0(" entry_point_position)
            if(entry_point_position EQUAL -1)
                list(APPEND shader_blob_errors "${blob_name}: missing MSL main0 entry point")
            endif()
        endif()
    endforeach()

    file(GLOB actual_shader_blobs LIST_DIRECTORIES FALSE
        "${MU_SHADER_BLOB_DIR}/*.spv"
        "${MU_SHADER_BLOB_DIR}/*.msl"
        "${MU_SHADER_BLOB_DIR}/*.dxil"
    )
    foreach(blob_path IN LISTS actual_shader_blobs)
        get_filename_component(blob_name "${blob_path}" NAME)
        if(NOT blob_name IN_LIST MU_SHADER_BLOB_NAMES)
            list(APPEND shader_blob_errors "${blob_name}: unexpected file")
        endif()
    endforeach()

    # The SPIR-V without clip distances: required beside the checked-in blobs, checked wherever it is.
    # A build that compiles them puts them in MU_SHADER_NO_CLIP_DISTANCE_BLOB_DIR, outside the folder the game reads.
    set(no_clip_dir "${MU_SHADER_BLOB_DIR}/${MU_SHADER_NO_CLIP_DISTANCE_DIR_NAME}")
    if(DEFINED MU_SHADER_NO_CLIP_DISTANCE_BLOB_DIR AND NOT MU_SHADER_NO_CLIP_DISTANCE_BLOB_DIR STREQUAL "")
        set(no_clip_dir "${MU_SHADER_NO_CLIP_DISTANCE_BLOB_DIR}")
    endif()
    file(REAL_PATH "${MU_SHADER_BLOB_DIR}" blob_dir_path)
    file(REAL_PATH "${CMAKE_CURRENT_LIST_DIR}/../src/shaders/compiled" checked_in_dir_path)
    if(IS_DIRECTORY "${no_clip_dir}" OR blob_dir_path STREQUAL checked_in_dir_path)
        foreach(blob_name IN LISTS MU_SHADER_NO_CLIP_DISTANCE_BLOB_NAMES)
            set(blob_path "${no_clip_dir}/${blob_name}")
            set(error_name "${MU_SHADER_NO_CLIP_DISTANCE_DIR_NAME}/${blob_name}")
            if(NOT EXISTS "${blob_path}" OR IS_DIRECTORY "${blob_path}" OR IS_SYMLINK "${blob_path}")
                list(APPEND shader_blob_errors "${error_name}: missing file")
                continue()
            endif()
            file(READ "${blob_path}" blob_header LIMIT 4 HEX)
            if(NOT blob_header STREQUAL "03022307")
                list(APPEND shader_blob_errors "${error_name}: invalid SPIR-V header ${blob_header}")
                continue()
            endif()
            mu_spirv_declares_clip_distance(declares_clip_distance "${blob_path}")
            if(declares_clip_distance)
                list(APPEND shader_blob_errors "${error_name}: declares the ClipDistance capability")
            endif()
        endforeach()
        file(GLOB actual_no_clip_blobs LIST_DIRECTORIES TRUE "${no_clip_dir}/*")
        foreach(blob_path IN LISTS actual_no_clip_blobs)
            get_filename_component(blob_name "${blob_path}" NAME)
            if(NOT blob_name IN_LIST MU_SHADER_NO_CLIP_DISTANCE_BLOB_NAMES)
                list(APPEND shader_blob_errors "${MU_SHADER_NO_CLIP_DISTANCE_DIR_NAME}/${blob_name}: unexpected file")
            endif()
        endforeach()
    endif()
    # A build that ships them (Android) staged them under the shaders' own names.
    if(MU_SHADER_STAGED_WITHOUT_CLIP_DISTANCE)
        foreach(blob_name IN LISTS MU_SHADER_NO_CLIP_DISTANCE_BLOB_NAMES)
            if(EXISTS "${MU_SHADER_BLOB_DIR}/${blob_name}")
                mu_spirv_declares_clip_distance(declares_clip_distance "${MU_SHADER_BLOB_DIR}/${blob_name}")
                if(declares_clip_distance)
                    list(APPEND shader_blob_errors
                        "${blob_name}: declares the ClipDistance capability, which this target does not ask for")
                endif()
            endif()
        endforeach()
    endif()

    if(shader_blob_errors)
        list(JOIN shader_blob_errors "\n  - " shader_blob_error_text)
        message(FATAL_ERROR
            "Shader blob validation failed for ${MU_SHADER_BLOB_DIR}:\n"
            "  - ${shader_blob_error_text}"
        )
    endif()

    list(LENGTH MU_SHADER_BLOB_NAMES shader_blob_count)
    message(STATUS "Validated ${shader_blob_count} shader blobs in ${MU_SHADER_BLOB_DIR}")
endblock()
