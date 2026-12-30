#ifndef STORAGE_DEMO_H_
#define STORAGE_DEMO_H_

#include "_config/storage_config.h"

namespace storage {
	void var_exist_cmd(int argc, char * argv[]);
	void var_delete_cmd(int argc, char * argv[]);
	void var_delete_all_cmd(int argc, char * argv[]);

	void var_load_dec_cmd(int argc, char * argv[]);
	void var_load_str_cmd(int argc, char * argv[]);

	void var_save_dec_cmd(int argc, char * argv[]);
	void var_save_str_cmd(int argc, char * argv[]);
	
	void var_list_cmd(int argc, char * argv[]);
}

#endif /* STORAGE_DEMO_H_ */
