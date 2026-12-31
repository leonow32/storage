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

void exist_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char   var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	debug(exists(var_name));
}

void remove_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char   var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	debug(remove(var_name));
}

void remove_all_cmd(int argc, char * argv[]) {
	debug(remove_all());
}

void load_dec_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	uint32_t var_value = 0;
	debug(load_dec(var_name, &var_value));
	printf("%" PRIu32 "\n", var_value);
}

void load_str_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	char var_value[100] = {0};
	debug(load_str(var_name, var_value, sizeof(var_value)));
	printf("%s\n", var_value);
}

void save_dec_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:dec");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	uint32_t var_value = 0;
	if(parse_dec(argv[2], &var_value)) return;

	debug(save_dec(var_name, var_value));
}

void save_str_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:str");

	char var_name[STORAGE_VAR_NAME_BUF_SIZE] = {0};
	if(parse_ascii_string(argv[1], var_name, sizeof(var_name))) return;

	char var_value[100] = {0};
	if(parse_ascii_string(argv[2], var_value, sizeof(var_value))) return;

	debug(save_str(var_name, var_value));
}

void list_cmd(int argc, char * argv[]) {
	list();
}

}
#endif
#endif
