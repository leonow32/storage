#ifndef STORAGE_DEMO_H_
#define STORAGE_DEMO_H_

#include "_config/storage_config.h"

namespace storage {
	void exist_cmd(int argc, char * argv[]);
	void remove_cmd(int argc, char * argv[]);
	void remove_all_cmd(int argc, char * argv[]);

	void load_dec_cmd(int argc, char * argv[]);
	void load_str_cmd(int argc, char * argv[]);

	void save_dec_cmd(int argc, char * argv[]);
	void save_str_cmd(int argc, char * argv[]);
	
	void list_cmd(int argc, char * argv[]);
}

#endif /* STORAGE_DEMO_H_ */
