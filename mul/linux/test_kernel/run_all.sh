#!/bin/bash

function run_man() 
{
	insmod tiny_unit_sanity.ko
	sleep 1
	rmmod tiny_unit_sanity
	
	insmod dbg_sanity.ko
	sleep 1
	rmmod dbg_sanity
	
	insmod dummy_fn_sanity.ko
	sleep 1
	rmmod dummy_fn_sanity
	
	insmod buf_printf_sanity.ko
	sleep 1
	rmmod buf_printf_sanity
	
	insmod sl_list_unit.ko
	sleep 1
	rmmod sl_list_unit
	
	insmod constructor_unit.ko
	sleep 1
	rmmod constructor_unit
	
	insmod constructor_pri_unit.ko
	sleep 1
	rmmod constructor_pri_unit
	
	insmod t_base.ko
	sleep 1
	rmmod t_base
}

for file in *.ko; do
	echo $file
	insmod $file; sleep 1; rmmod $file
done

