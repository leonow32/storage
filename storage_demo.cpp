#include "_config/_config.h"
#if COMPONENT_STORAGE
#include "storage.h"
#include "storage_demo.h"
#include "uCosmos/uCosmos.h"
#if STORAGE_USE_DEMO_COMMANDS

namespace storage {
	
void test_cmd(int argc, char * argv[]) {
	char name[100] = {0};
	size_t name_len = 0;
	if(parse_ascii_string(argv[1], name, &name_len, sizeof(name))) return;

	FILE *read_file = fopen(name, "rb");

	if(read_file == nullptr) {
		LOGE("Nie udało się odczytać pliku %s", name);
		return;
	}
	
	int counter = 0;

	while(1) {
		int chr = fgetc(read_file);

		if(chr == EOF) {
			goto koniec;
		}
			
		printf("%c", chr);
		counter++;
	}

	koniec:
	fclose(read_file);
	LOGI("Koniec pliku, długość: %d", counter);

}

void set_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str value:dec");

	char name[32];
	size_t name_len = sizeof(name);
	if(parse_ascii_string(argv[1], name, &name_len, sizeof(name), 1) != parse_ok) return;

	uint8_t value;
	if(parse_dec(argv[2], &value) != parse_ok) return;

	set(name, value);
}

void get_cmd(int argc, char * argv[]) {
	CMD_HELP("name:str default_value:dec");

	char name[32];
	size_t name_len = sizeof(name);
	if(parse_ascii_string(argv[1], name, &name_len, sizeof(name), 1) != parse_ok) return;

	uint8_t default_value;
	if(parse_dec(argv[2], &default_value) != parse_ok) return;

	uint8_t value = get(name, default_value);
	LOGI("value = %" PRIu8, value);
}

}
#endif
#endif
