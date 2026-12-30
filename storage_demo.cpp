#include "_config/_config.h"
#if COMPONENT_STORAGE
#include "storage.h"
#include "storage_demo.h"
#include "uCosmos/uCosmos.h"
#if STORAGE_USE_DEMO_COMMANDS

namespace storage {

static void debug(bool result) {
	if(result) print_true();
	else       print_false();
}

void var_exist_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char   var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	debug(var_exists(var_name));
}

void var_delete_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char   var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	debug(var_delete(var_name));
}

void var_delete_all_cmd(int argc, char * argv[]) {
	debug(var_delete_all());
}

void var_load_dec_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	uint32_t var_value = 0;
	if(!var_load_dec(var_name, &var_value, 0)) {
		LOGE("Failed to load %s", var_name);
		return;
	}
	printf("%" PRIu32 "\n", var_value);
}

void var_load_str_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	char var_value[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(!var_load_str(var_name, var_value, sizeof(var_value))) {
		LOGE("Failed to load %s", var_name);
		return;
	}
	printf("%s\n", var_value);
}

void var_save_dec_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:dec");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	uint32_t var_value = 0;
	if(parse_dec(argv[2], &var_value)) return;

	if(!var_save_dec(var_name, var_value)) {
		LOGE("Failed to save %s", var_name);
		return;
	}
	print_ok();
}

void var_save_str_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	char var_value[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[2], var_value, sizeof(var_value))) return;

	if(!var_save_str(var_name, var_value)) {
		LOGE("Failed to save %s", var_name);
		return;
	}
	print_ok();
}

void var_list_cmd(int argc, char * argv[]) {
	var_list();
}

}
#endif
#endif
