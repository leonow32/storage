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

	void path_get(const char * var_name, char * path);
	bool var_check(const char * path);
	void print_file(const char * path);

	void set(const char * name, const uint8_t value);
	uint8_t get(const char * name, const uint8_t default_value);

	
}

#endif /* STORAGE_H_ */
#endif
