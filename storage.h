#ifndef STORAGE_H_
#define STORAGE_H_
#if COMPONENT_STORAGE

#include <stdint.h>
#include "_config/storage_config.h"
#include "uCosmos/uCosmos.h"

#if STORAGE_CONFIG_VERSION < 261226
	#error "The version of the configuration file stored in the repository is not supported. Please copy `storage/template/storage_config.h` to your `_config` folder."
#endif

namespace storage {
	void init(void);

	bool var_exists(const char * var_name);
	bool var_delete(const char * var_name); // todo
	bool var_delete_all(void);

	bool var_load_dec(const char * var_name, uint32_t * var_value, uint32_t default_value);
	bool var_load_str(const char * var_name, char * var_value, size_t buffer_size);

	bool var_save_dec(const char * var_name, uint32_t var_value);
	bool var_save_str(const char * var_name, const char * var_value);

	void var_list(void);

	// void print_file(const char * path);

	// void set(const char * name, const uint8_t value);
	// uint8_t get(const char * name, const uint8_t default_value);

	
}

#endif /* STORAGE_H_ */
#endif
