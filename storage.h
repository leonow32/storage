#ifndef STORAGE_H_
#define STORAGE_H_
#if COMPONENT_STORAGE

#include <stdint.h>
#include "_config/storage_config.h"
#include "uCosmos/uCosmos.h"

#if STORAGE_CONFIG_VERSION < 261231
	#error "The version of the configuration file stored in the repository is not supported. Please copy `storage/template/storage_config.h` to your `_config` folder."
#endif

namespace storage {
	void init(void);

	bool exists(const char * var_name);
	bool remove(const char * var_name);
	bool remove_all(void);

	bool load_dec(const char * var_name, uint32_t * var_value, uint32_t default_value = 0);
	bool load_str(const char * var_name, char * var_value, size_t buffer_size);

	bool save_dec(const char * var_name, uint32_t var_value);
	bool save_str(const char * var_name, const char * var_value);

	void list(void);
}

#endif /* STORAGE_H_ */
#endif
