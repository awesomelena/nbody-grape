set root [file normalize [file join [file dirname [info script]] ..]]
set proj nbody_grape
set part xc7z020clg400-1

create_project $proj $root/fpga/$proj -part $part -force

catch { set_property board_part tul.com.tw:pynq-z2:part0:1.0 [current_project] }

add_files [list $root/rtl/pkg/nbody_formats_pkg.sv $root/rtl/pkg/nbody_types_pkg.sv]
add_files [glob $root/rtl/common/*.sv $root/rtl/arith/*.sv $root/rtl/core/*.sv $root/rtl/axi/*.sv]
set_property verilog_define NB_USE_XPM [current_fileset]
# add_files -fileset constrs_1 $root/fpga/constr/top.xdc   ;# TODO: CDC constraints

# TODO: Block Design