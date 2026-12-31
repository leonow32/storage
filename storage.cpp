#include "_config/_config.h"
#if COMPONENT_STORAGE
#include "storage.h"
#include "_config/storage_config.h"

#if ESP_PLATFORM
	#include "nvs_flash.h"
#elif PICO_RP2040 || PICO_RP2350

#elif WIN32 || WIN64
	#include <filesystem>
	#include <cstdio>
	#include <cstring>
	#include <string>
#elif __linux__
	#include <filesystem>
	#include <cstdio>
	#include <cstring>
	#include <string>
#endif

namespace storage {

#if ESP_PLATFORM
	static nvs_handle_t nvs_handle;

	void init(void) {
		LOGI("%s", __func__);
		esp_err_t err = nvs_flash_init();
		if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
			ESP_ERROR_CHECK(nvs_flash_erase());
			err = nvs_flash_init();
		}
		ESP_ERROR_CHECK(err);
		ESP_ERROR_CHECK(nvs_open(STORAGE_NAMESPACE, NVS_READWRITE, &nvs_handle));
	}

	bool exists(const char * var_name) {
		if(var_name == nullptr) 		return false;
		return nvs_find_key(nvs_handle, var_name, nullptr) == ESP_OK;
	}

	bool remove(const char * var_name) {
		if(nvs_erase_key(nvs_handle, var_name) != ESP_OK) return false;
		if(nvs_commit(nvs_handle) != ESP_OK) return false;
		return true;
	}

	bool remove_all(void) {
		if(nvs_erase_all(nvs_handle) != ESP_OK) return false;
		if(nvs_commit(nvs_handle) != ESP_OK) return false;
		return true;
	}

	bool load_dec(const char * var_name, uint32_t * var_value, uint32_t default_value) {
		if(var_name == nullptr) 		return false;
		if(var_value == nullptr) 		return false;
		uint32_t value = default_value;
		bool result = nvs_get_u32(nvs_handle, var_name, &value) == ESP_OK;
		*var_value = value;
		return result;
	}

	bool load_str(const char * var_name, char * var_value, size_t buffer_size) {
		if(var_name == nullptr) 		return false;
		if(var_value == nullptr) 		return false;
		if(buffer_size == 0) 			return false;
		
		size_t length = buffer_size;
		if(nvs_get_str(nvs_handle, var_name, var_value, &length) != ESP_OK) return false;
		if(nvs_commit(nvs_handle) != ESP_OK) return false;
		return true;
	}

	bool save_dec(const char * var_name,uint32_t var_value) {
		if(var_name == nullptr) 		return false;

		return nvs_set_u32(nvs_handle, var_name, var_value) == ESP_OK;
	}

	bool save_str(const char * var_name, const char * var_value) {
		if(var_name == nullptr) 		return false;
		if(var_value == nullptr) 		return false;

		if(nvs_set_str(nvs_handle, var_name, var_value) != ESP_OK) return false;
		if(nvs_commit(nvs_handle) != ESP_OK) return false;
		return true;
	}

	struct nvs_entry {
		uint8_t  ns;         // Namespace ID
		uint8_t  type;       // type of value
		uint8_t  span;       // Number of entries used for this item
		uint8_t  rvs;        // Reserved, should be 0xFF
		uint32_t crc;        // crc
		char     key[16];    // key in Ascii
		union {
			uint64_t data;       // primitive value
			struct {
				uint16_t data_size;
				uint16_t reserved;
				uint32_t data_crc;
			} var_length;
		};
	};

	struct nvs_page {                                    // For nvs entries - 1 page is 4096 bytes
		uint8_t   header[32];
		uint8_t   bitmap[32];
		nvs_entry entry[126];
	};

	static nvs_page buf;

	static uint8_t find_ns_id(const esp_partition_t* nvs, const char* ns) {
		esp_err_t result = ESP_OK;                 // result of reading partition
		uint32_t  offset = 0;                      // Offset in nvs partition
		uint8_t   i;                               // Index in entry 0..125
		uint8_t   bm;                              // bitmap for an entry
		uint8_t   res = 0xFF;                      // Function result

		while(offset < nvs->size) {
			result = esp_partition_read(nvs, offset, &buf, sizeof(nvs_page));
			if(result != ESP_OK) {
				printf("Error reading NVS!\n");
				break;
			}
			
			i = 0;
			while(i<126) {
				bm = (buf.bitmap[i/4] >> ((i%4) * 2)) & 0x03;  // Get bitmap for this entry
				if ((bm == 2) && (buf.entry[i].ns == 0) && (strcmp(ns, buf.entry[i].key) == 0))	{
					res = buf.entry[i].data & 0xFF;                      // Return the ID
					offset = nvs->size;                                  // stop outer loop as well
					break;
				}
				else {
					if(bm==2) {
						i += buf.entry[i].span;                             // Next entry
					}
					else {
						i++;
					}
				}
			}
			offset += sizeof(nvs_page);                              // Prepare to read next page in nvs
		}
		return res;
	}

	void list(void) {
		esp_partition_iterator_t  pi;                              // Iterator for find
		const esp_partition_t*    nvs;                             // ptr to partition struct
		uint8_t                   pagenr = 0;                      // Page number in NVS
		uint8_t                   i;                               // Index in entry 0..125
		uint8_t                   bm;                              // bitmap for an entry
		uint32_t                  offset = 0;                      // Offset in nvs partition
		uint8_t                   namespace_ID;                    // Namespace ID found
	
		// Get partition iterator for this partition
		pi = esp_partition_find(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, STORAGE_NAMESPACE);
		if(pi) {
			nvs = esp_partition_get(pi);                          // Get partition struct
			esp_partition_iterator_release(pi);                   // Release the iterator
			printf("Partition %s found, %" PRIu32 " bytes \n", STORAGE_NAMESPACE, nvs->size);
		}
		else {
			printf("Partition %s not found!\n", STORAGE_NAMESPACE);
			return;
		}
	
		namespace_ID = find_ns_id(nvs, STORAGE_NAMESPACE);
	
		printf("Name            Ty Value\n");
		
		while(offset < nvs->size) {
			ESP_ERROR_CHECK(esp_partition_read(nvs, offset, &buf, sizeof(nvs_page)));
			
			i = 0;
			while(i < 126) {
				bm = (buf.bitmap[i/4] >> ((i % 4) * 2)) & 0x03;  // Get bitmap for this entry
				if(bm == 2) {
					if((namespace_ID == 0xFF) || ( buf.entry[i].ns == namespace_ID)) {                     // Show all if ID = 0xFF otherwise just my namespace
						printf("%-15s ", buf.entry[i].key);
						printf("%02X ",  buf.entry[i].type);
						switch(buf.entry[i].type) {
							case 1:
								printf("%02X       ", uint8_t(buf.entry[i].data));
								printf("%u ",  uint8_t(buf.entry[i].data));
								break;
							
							case 2:
								printf("%04X     ", uint16_t(buf.entry[i].data));
								printf("%u ",  uint16_t(buf.entry[i].data));
								break;

							case 4:
								printf("%08lX ", uint32_t(buf.entry[i].data));
								printf("%lu ",  uint32_t(buf.entry[i].data));
								break;

							case 0x21:
								{
									size_t span = buf.entry[i].span;
									size_t data_size = buf.entry[i].var_length.data_size;
									size_t available_size = (span > 1 && i + span <= 126)
										? (span - 1) * sizeof(nvs_entry)
										: 0;
									if(span > 1 && i + span <= 126 && data_size <= available_size) {
										const char * value = reinterpret_cast<const char *>(&buf.entry[i + 1]);
										if(data_size > 0 && value[data_size - 1] == '\0') data_size--;
										printf("%.*s", static_cast<int>(data_size), value);
									}
									else {
										printf("<invalid>");
									}
								}
								break;
							
							default:
								printf("%16llX ", uint64_t(buf.entry[i].data));
								printf("%llu ",  uint64_t(buf.entry[i].data));
								break;
						}
						printf("\n");
					}
					i += buf.entry[i].span;                              // Next entry
				}
				else {
					i++;
				}
			}
			offset += sizeof(nvs_page);                              // Prepare to read next page in nvs
			pagenr++;
		}
	}
#elif PICO_RP2040 || PICO_RP2350

#elif WIN32 || WIN64 || __linux__
	void init(void) {
		LOGI("%s", __func__);
	}

	static void path_get(const char * var_name, char * path) {
		snprintf(path, STORAGE_PATH_SIZE, "%s/%s.txt", STORAGE_FOLDER, var_name);
		LOGI("%s(var_name=%s) -> %s", __func__, var_name, path);
	}

	bool exists(const char * var_name) {
		if(var_name == nullptr) 		return false;

		char path[STORAGE_VAR_NAME_BUF_SIZE+10] = {0};
		path_get(var_name, path);

		FILE *file = fopen(path, "rb");
		if(file == nullptr) 			return false;
		fclose(file);
		return true;
	}

	bool load_str(const char * var_name, char * var_value, size_t buffer_size) {
		if(var_name == nullptr) 		return false;
		if(var_value == nullptr) 		return false;
		if(buffer_size == 0) 			return false;

		char path[STORAGE_VAR_NAME_BUF_SIZE+10] = {0};
		path_get(var_name, path);

		FILE *file = fopen(path, "rb");
		if(file == nullptr) 			return false;

		size_t bytes_read = fread(var_value, 1, buffer_size - 1, file);
		if(ferror(file) != 0) {
			fclose(file);
			return false;
		}
		var_value[bytes_read] = '\0';

		return fclose(file) == 0;
	}

	bool save_str(const char * var_name, const char * var_value) {
		if(var_name == nullptr) 		return false;
		if(var_value == nullptr) 		return false;

		char path[STORAGE_VAR_NAME_BUF_SIZE+10] = {0};
		path_get(var_name, path);

		FILE *file = fopen(path, "wb");
		if(file == nullptr) 			return false;

		bool success = true;
		size_t value_size = strlen(var_value);
		if(value_size > 0 && fwrite(var_value, 1, value_size, file) != value_size) {
			success = false;
		}
		if(ferror(file) != 0) {
			success = false;
		}
		if(fclose(file) != 0) {
			success = false;
		}

		return success;
	}

	void list(void) {
		try {
			for(const auto &entry : std::filesystem::directory_iterator(STORAGE_FOLDER)) {
				if(!entry.is_regular_file() || entry.path().extension() != ".txt") {
					continue;
				}

				const std::string path = entry.path().string();
				const std::string name = entry.path().filename().string();
				FILE *file = fopen(path.c_str(), "rb");
				char content[41] = {0};
				if(file != nullptr) {
					size_t content_index = 0;
					int character;
					while((character = fgetc(file)) != EOF && content_index < 40) {
						content[content_index++] = static_cast<char>(character);
					}
					content[content_index] = '\0';
					fclose(file);
				}
				else {
					strncpy(content, "[read error]", sizeof(content) - 1);
					content[sizeof(content) - 1] = '\0';
				}

				printf("%-32.32s %-40.40s\n", name.c_str(), content);
			}
		}
		catch(const std::filesystem::filesystem_error &error) {
			LOGE("Nie można otworzyć folderu %s: %s", STORAGE_FOLDER, error.what());
		}
	}

	void print_file(const char * path) {
		LOGI("%s(path=%s)", __func__, path);
		FILE *file = fopen(path, "rb");
		if(file == nullptr) {LOGE("Can't open %s", path); return;}
		int counter = 0;

		while(1) {
			int chr = fgetc(file);

			if(chr == EOF) {
				break;
			}
				
			printf("%c", chr);
			counter++;
		}

		fclose(file);
		printf("\n");
		LOGI("End of file, length: %d", counter);
	}

	void set(const char * name, const uint8_t value) {
		LOGI("%s(name=%s, value=%" PRIu8 ")", __func__, name, value);

		if(name == nullptr || std::strchr(name, ' ') != nullptr) {
			LOGE("Nieprawidłowa nazwa zmiennej");
			return;
		}

		FILE *read_file = fopen(STORAGE_FILE, "rb");
		std::string content;
		if(read_file != nullptr) {
			int character;
			while((character = fgetc(read_file)) != EOF) {
				content.push_back(char(character));
			}
			if(ferror(read_file) != 0) {
				LOGE("Nie udało się odczytać pliku %s", STORAGE_FILE);
			}
			fclose(read_file);
		}

		std::string updated;
		bool found = false;
		size_t position = 0;
		while(position < content.size()) {
			std::size_t newline = content.find('\n', position);
			if(newline == std::string::npos) {
				newline = content.size();
			}

			std::string line = content.substr(position, newline - position);
			bool has_carriage_return = !line.empty() && line.back() == '\r';
			if(has_carriage_return) {
				line.pop_back();
			}

			std::size_t separator = line.find(' ');
			if(separator != std::string::npos && line.substr(0, separator) == name) {
				line = std::string(name) + " " + std::to_string(value);
				found = true;
			}

			updated += line;
			if(has_carriage_return) {
				updated += '\r';
			}
			if(newline < content.size()) {
				updated += '\n';
				position = newline + 1;
			} else {
				position = content.size();
			}
		}

		if(!found) {
			if(!updated.empty() && updated.back() != '\n') {
				updated += '\n';
			}
			updated += std::string(name) + " " + std::to_string(value) + "\n";
		}

		FILE *write_file = fopen(STORAGE_FILE, "wb");
		if(write_file == nullptr) {
			LOGE("Nie można otworzyć pliku przechowywania do zapisu");
			return;
		}

		if(fputs(updated.c_str(), write_file) == EOF) {
			LOGE("Nie udało się zapisać pliku przechowywania");
		}

		if(fclose(write_file) != 0) {
			LOGE("Nie udało się zamknąć pliku przechowywania");
		}
	}

	uint8_t get(const char * name, const uint8_t default_value) {
		const char *log_name = name != nullptr ? name : "(null)";
		LOGI("%s(name=%s, default_value=%" PRIu8 ")", __func__, log_name, default_value);

		if(name == nullptr || std::strchr(name, ' ') != nullptr) {
			LOGE("Nieprawidłowa nazwa zmiennej");
			return default_value;
		}

		FILE *read_file = fopen(STORAGE_FILE, "rb");
		if(read_file == nullptr) {
			return default_value;
		}

		std::string content;
		int character;
		while((character = fgetc(read_file)) != EOF) {
			content.push_back(char(character));
		}
		if(ferror(read_file) != 0) {
			LOGE("Nie udało się odczytać pliku %s", STORAGE_FILE);
			fclose(read_file);
			return default_value;
		}
		fclose(read_file);

		size_t position = 0;
		while(position < content.size()) {
			std::size_t newline = content.find('\n', position);
			if(newline == std::string::npos) {
				newline = content.size();
			}

			std::string line = content.substr(position, newline - position);
			if(!line.empty() && line.back() == '\r') {
				line.pop_back();
			}

			std::size_t separator = line.find(' ');
			if(separator != std::string::npos && line.substr(0, separator) == name) {
				std::string value = line.substr(separator + 1);
				if(!value.empty()) {
					bool is_decimal = true;
					unsigned int parsed_value = 0;
					for(char digit : value) {
						if(digit < '0' || digit > '9') {
							is_decimal = false;
							break;
						}
						parsed_value = parsed_value * 10u + static_cast<unsigned int>(digit - '0');
						if(parsed_value > UINT8_MAX) {
							is_decimal = false;
							break;
						}
					}
					if(is_decimal) {
						return static_cast<uint8_t>(parsed_value);
					}
				}
			}

			position = newline < content.size() ? newline + 1 : content.size();
		}

		return default_value;
	}
#endif

}

#endif
