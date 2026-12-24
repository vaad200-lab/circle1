cmake_minimum_required(VERSION 3.21)
project(circle LANGUAGES C ASM)
psn00bsdk_add_executable(circle GPREL main.c)

psn00bsdk_add_cd_image(
    iso          # target name
    circle       # output: circle.bin + circle.cue
    iso.xml
    DEPENDS circle system.cnf
)
