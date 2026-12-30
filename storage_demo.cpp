#include "_config/_config.h"
#if COMPONENT_STORAGE
#include "storage.h"
#include "storage_demo.h"
#include "uCosmos/uCosmos.h"
#if STORAGE_USE_DEMO_COMMANDS

namespace storage {
	
// void load_file_cmd(int argc, char * argv[]) {
// 	char   var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
// 	size_t var_name_len = 0;
// 	if(parse_ascii_string(argv[1], var_name, &var_name_len, sizeof(var_name))) return;

// 	char path[STORAGE_VAR_NAME_BUF_SIZE+10] = {0};
// 	path_get(var_name, path);

// 	print_file(path);
// 	print_ok();
// }

void var_exist_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char   var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	size_t var_name_len = 0;
	if(parse_ascii_string(argv[1], var_name, &var_name_len, sizeof(var_name))) return;

	bool result = var_exists(var_name);
	printf("%s\n", result ? "true" : "false");
}

void var_save_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	size_t var_name_len = 0;
	if(parse_ascii_string(argv[1], var_name, &var_name_len, sizeof(var_name))) return;

	char var_value[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	size_t var_value_len = 0;
	if(parse_ascii_string(argv[2], var_value, &var_value_len, sizeof(var_value))) return;

	if(!var_save(var_name, var_value)) {
		LOGE("Failed to save %s", var_name);
		return;
	}
	print_ok();
}

void var_save_dec_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:dec");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	size_t var_name_len = 0;
	if(parse_ascii_string(argv[1], var_name, &var_name_len, sizeof(var_name))) return;

	uint32_t var_value = 0;
	if(parse_dec(argv[2], &var_value)) return;

	if(!var_save_dec(var_name, var_value)) {
		LOGE("Failed to save %s", var_name);
		return;
	}
	print_ok();
}

void var_load_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	size_t var_name_len = 0;
	if(parse_ascii_string(argv[1], var_name, &var_name_len, sizeof(var_name))) return;

	char var_value[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(!var_load(var_name, var_value, sizeof(var_value))) {
		LOGE("Failed to load %s", var_name);
		return;
	}
	printf("%s\n", var_value);
}

void var_load_dec_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	size_t var_name_len = 0;
	if(parse_ascii_string(argv[1], var_name, &var_name_len, sizeof(var_name))) return;

	uint32_t var_value = 0;
	if(!var_load_dec(var_name, &var_value, 0)) {
		LOGE("Failed to load %s", var_name);
		return;
	}
	printf("%" PRIu32 "\n", var_value);
}

void var_list_cmd(int argc, char * argv[]) {
	var_list();
}

// void set_cmd(int argc, char * argv[]) {
// 	CMD_HELP("name:str value:dec");

// 	char name[32];
// 	size_t name_len = sizeof(name);
// 	if(parse_ascii_string(argv[1], name, &name_len, sizeof(name), 1) != parse_ok) return;

// 	uint8_t value;
// 	if(parse_dec(argv[2], &value) != parse_ok) return;

// 	set(name, value);
// }

// void get_cmd(int argc, char * argv[]) {
// 	CMD_HELP("name:str default_value:dec");

// 	char name[32];
// 	size_t name_len = sizeof(name);
// 	if(parse_ascii_string(argv[1], name, &name_len, sizeof(name), 1) != parse_ok) return;

// 	uint8_t default_value;
// 	if(parse_dec(argv[2], &default_value) != parse_ok) return;

// 	uint8_t value = get(name, default_value);
// 	LOGI("value = %" PRIu8, value);
// }

}
#endif
#endif
