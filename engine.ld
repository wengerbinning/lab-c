/*
 * engine linker script
 */

SECTIONS
{
	. = ALIGN(8);
	__engine_default_table_head = .;
	__engine_default_table : {
		KEEP(*(__engine_default_table))
	}
	__engine_default_table_foot = .;

	. = ALIGN(8);
	__engine_request_table_head = .;
	__engine_request_table : {
		KEEP(*(__engine_request_table))
	}
	__engine_request_table_foot = .;
}
INSERT AFTER .data;
