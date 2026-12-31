#include "_config/_config.h"
#if COMPONENT_STORAGE
#include "storage.h"
#include "_config/storage_config.h"

#if ESP_PLATFORM
	#include "nvs_flash.h"
#elif PICO_RP2040 || PICO_RP2350
	#include <cstdio>
	#include <cstring>
	#include <cstdlib>
	#include "pico.h"
	#include "pico/stdlib.h"
	#include "pico/flash.h"
	#include "hardware/flash.h"
#elif WIN32 || WIN64 || __linux__
	#include <filesystem>
	#include <cstdio>
	#include <cstring>
	#include <string>
	#include <charconv>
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
	static constexpr uint32_t pico_storage_magic = 0x55534F53u;
	static constexpr uint32_t pico_storage_record_magic = 0x52454344u;
	static constexpr uint32_t pico_storage_version = 1u;
	static constexpr uint32_t pico_storage_align = 4u;
	static constexpr uint32_t pico_storage_type_dec = 1u;
	static constexpr uint32_t pico_storage_type_str = 2u;

	struct pico_storage_header {
		uint32_t magic;
		uint32_t version;
		uint32_t used;
		uint32_t reserved;
	};

	struct pico_storage_record {
		uint32_t magic;
		uint16_t key_size;
		uint16_t type;
		uint32_t data_size;
		uint32_t checksum;
	};

	struct pico_flash_write {
		uint32_t offset;
		uint32_t size;
		const uint8_t *data;
	};

	static uint8_t pico_storage_buffer[STORAGE_FLASH_SIZE];

	static uint32_t align4(uint32_t value) {
		return (value + pico_storage_align - 1u) & ~(pico_storage_align - 1u);
	}

	static uint32_t pico_storage_offset(void) {
		uint32_t size = PICO_FLASH_SIZE_BYTES;
		uint32_t reserved = STORAGE_FLASH_SIZE;
		if(size < reserved) return 0xFFFFFFFFu;
		return size - reserved;
	}

	static const uint8_t *pico_storage_flash(void) {
		return reinterpret_cast<const uint8_t *>(XIP_BASE + pico_storage_offset());
	}

	static bool var_name_valid(const char *var_name) {
		if(var_name == nullptr) return false;

		size_t length = strlen(var_name);
		if(length == 0 || length >= STORAGE_VAR_NAME_BUF_SIZE) return false;

		for(size_t i = 0; i < length; i++) {
			unsigned char character = static_cast<unsigned char>(var_name[i]);
			if(character < 32 || character == '/' || character == '\\' ||
			   character == ':' || character == '*' || character == '?' ||
			   character == '"' || character == '<' || character == '>' || character == '|') {
				return false;
			}
		}
		return true;
	}

	static uint32_t pico_checksum(const void *key, uint16_t key_size, const void *data, uint32_t data_size) {
		uint32_t checksum = 2166136261u;
		const uint8_t *bytes = static_cast<const uint8_t *>(key);
		for(uint16_t i = 0; i < key_size; i++) {
			checksum ^= bytes[i];
			checksum *= 16777619u;
		}
		bytes = static_cast<const uint8_t *>(data);
		for(uint32_t i = 0; i < data_size; i++) {
			checksum ^= bytes[i];
			checksum *= 16777619u;
		}
		return checksum;
	}

	static bool pico_storage_ready(void) {
		if(pico_storage_offset() == 0xFFFFFFFFu) return false;
		if(STORAGE_FLASH_SIZE < sizeof(pico_storage_header)) return false;
		return true;
	}

	static void pico_init_buffer(void) {
		memset(pico_storage_buffer, 0xFF, sizeof(pico_storage_buffer));
		pico_storage_header *header = reinterpret_cast<pico_storage_header *>(pico_storage_buffer);
		header->magic = pico_storage_magic;
		header->version = pico_storage_version;
		header->used = sizeof(pico_storage_header);
		header->reserved = 0;
	}

	static void pico_flash_write_callback(void *param) {
		pico_flash_write *write = static_cast<pico_flash_write *>(param);
		flash_range_erase(write->offset, align4(write->size));
		for(uint32_t page = 0; page < write->size; page += FLASH_PAGE_SIZE) {
			flash_range_program(write->offset + page, write->data + page, FLASH_PAGE_SIZE);
		}
	}

	static bool pico_flash_write_all(uint32_t offset, const uint8_t *data, uint32_t size) {
		if(size == 0 || (size % FLASH_PAGE_SIZE) != 0) return false;
		pico_flash_write write = {offset, size, data};
		return flash_safe_execute(pico_flash_write_callback, &write, 1000) == PICO_OK;
	}

	void init(void) {
		LOGI("%s", __func__);
		pico_storage_ready();
	}

	static bool pico_header_valid(const pico_storage_header *header) {
		return header != nullptr &&
		       header->magic == pico_storage_magic &&
		       header->version == pico_storage_version &&
		       header->used >= sizeof(pico_storage_header) &&
		       header->used <= STORAGE_FLASH_SIZE;
	}

	static bool pico_find_record(const char *var_name, uint32_t *record_offset, pico_storage_record *record_out) {
		if(!pico_storage_ready() || !var_name_valid(var_name)) return false;

		const uint8_t *storage = pico_storage_flash();
		const pico_storage_header *header = reinterpret_cast<const pico_storage_header *>(storage);
		if(!pico_header_valid(header)) return false;

		uint32_t position = sizeof(pico_storage_header);
		while(position + sizeof(pico_storage_record) <= header->used) {
			const pico_storage_record *record = reinterpret_cast<const pico_storage_record *>(storage + position);
			if(record->magic != pico_storage_record_magic) break;

			uint32_t record_size = align4(sizeof(pico_storage_record) + record->key_size + record->data_size);
			if(record_size == 0 || position + record_size > header->used || position + record_size > STORAGE_FLASH_SIZE) break;

			const char *key = reinterpret_cast<const char *>(storage + position + sizeof(pico_storage_record));
			if(record->key_size == strlen(var_name) && memcmp(key, var_name, record->key_size) == 0) {
				if(record_offset != nullptr) *record_offset = position;
				if(record_out != nullptr) *record_out = *record;
				return true;
			}
			position += record_size;
		}
		return false;
	}

	bool exists(const char *var_name) {
		return pico_find_record(var_name, nullptr, nullptr);
	}

	static bool pico_rewrite(uint32_t excluded_offset, uint32_t *excluded_end, const char *new_key, uint16_t new_key_size, uint16_t new_type, const void *new_data, uint32_t new_data_size) {
		pico_init_buffer();
		pico_storage_header *header = reinterpret_cast<pico_storage_header *>(pico_storage_buffer);
		uint32_t used = sizeof(pico_storage_header);

		const uint8_t *storage = pico_storage_flash();
		const pico_storage_header *old_header = reinterpret_cast<const pico_storage_header *>(storage);

		if(pico_header_valid(old_header)) {
			uint32_t position = sizeof(pico_storage_header);
			while(position + sizeof(pico_storage_record) <= old_header->used) {
				const pico_storage_record *record = reinterpret_cast<const pico_storage_record *>(storage + position);
				if(record->magic != pico_storage_record_magic) break;
				uint32_t record_size = align4(sizeof(pico_storage_record) + record->key_size + record->data_size);
				if(record_size == 0 || position + record_size > old_header->used || position + record_size > STORAGE_FLASH_SIZE)
					break;

				bool exclude = (excluded_offset != 0xFFFFFFFFu && position == excluded_offset);
				if(!exclude && new_key != nullptr && record->key_size == new_key_size) {
					const char *record_key = reinterpret_cast<const char *>(storage + position + sizeof(pico_storage_record));
					exclude = memcmp(record_key, new_key, new_key_size) == 0;
				}
				if(!exclude) {
					uint32_t copy_size = record_size;
					if(used + copy_size > STORAGE_FLASH_SIZE) return false;
					memcpy(pico_storage_buffer + used, storage + position, copy_size);
					used += copy_size;
				}
				else if(excluded_end != nullptr) {
					*excluded_end = position + record_size;
				}
				position += record_size;
			}
		}

		if(new_key != nullptr) {
			uint32_t record_size = align4(sizeof(pico_storage_record) + new_key_size + new_data_size);
			if(used + record_size > STORAGE_FLASH_SIZE) return false;

			pico_storage_record *record = reinterpret_cast<pico_storage_record *>(pico_storage_buffer + used);
			record->magic = pico_storage_record_magic;
			record->key_size = new_key_size;
			record->type = new_type;
			record->data_size = new_data_size;
			memcpy(pico_storage_buffer + used + sizeof(pico_storage_record), new_key, new_key_size);
			memcpy(pico_storage_buffer + used + sizeof(pico_storage_record) + new_key_size, new_data, new_data_size);
			record->checksum = pico_checksum(new_key, new_key_size, new_data, new_data_size);
			used += record_size;
		}

		header->used = used;
		return pico_flash_write_all(pico_storage_offset(), pico_storage_buffer, STORAGE_FLASH_SIZE);
	}

	bool remove(const char *var_name) {
		if(!var_name_valid(var_name)) return false;
		uint32_t offset = 0;
		if(!pico_find_record(var_name, &offset, nullptr)) return false;
		uint32_t excluded_end = 0;
		return pico_rewrite(offset, &excluded_end, nullptr, 0, 0, nullptr, 0);
	}

	bool remove_all(void) {
		if(!pico_storage_ready()) return false;
		pico_init_buffer();
		return pico_flash_write_all(pico_storage_offset(), pico_storage_buffer, STORAGE_FLASH_SIZE);
	}

	bool load_dec(const char *var_name, uint32_t *var_value, uint32_t default_value) {
		if(var_value == nullptr) return false;
		*var_value = default_value;

		uint32_t offset = 0;
		pico_storage_record record;
		if(!pico_find_record(var_name, &offset, &record)) return false;
		if(record.type != pico_storage_type_dec || record.data_size != sizeof(uint32_t)) return false;

		const uint8_t *storage = pico_storage_flash();
		const uint8_t *data = storage + offset + sizeof(pico_storage_record) + record.key_size;
		if(pico_checksum(var_name, record.key_size, data, record.data_size) != record.checksum) return false;
		memcpy(var_value, data, sizeof(uint32_t));
		return true;
	}

	bool load_str(const char *var_name, char *var_value, size_t buffer_size) {
		if(var_value == nullptr || buffer_size == 0) return false;
		var_value[0] = '\0';

		uint32_t offset = 0;
		pico_storage_record record;
		if(!pico_find_record(var_name, &offset, &record)) return false;
		if(record.type != pico_storage_type_str) return false;

		const uint8_t *storage = pico_storage_flash();
		const uint8_t *data = storage + offset + sizeof(pico_storage_record) + record.key_size;
		if(pico_checksum(var_name, record.key_size, data, record.data_size) != record.checksum) return false;
		if(record.data_size >= buffer_size) return false;

		memcpy(var_value, data, record.data_size);
		var_value[record.data_size] = '\0';
		return true;
	}

	bool save_dec(const char *var_name, uint32_t var_value) {
		if(!var_name_valid(var_name)) return false;

		uint32_t offset = 0;
		pico_storage_record record;
		if(pico_find_record(var_name, &offset, &record) &&
		   record.type == pico_storage_type_dec &&
		   record.data_size == sizeof(uint32_t)) {
			const uint8_t *storage = pico_storage_flash();
			const uint8_t *data = storage + offset + sizeof(pico_storage_record) + record.key_size;
			uint32_t current_value;
			memcpy(&current_value, data, sizeof(current_value));
			if(pico_checksum(var_name, record.key_size, data, record.data_size) == record.checksum && current_value == var_value) {
				return true;
			}
		}

		return pico_rewrite(0xFFFFFFFFu, nullptr, var_name, static_cast<uint16_t>(strlen(var_name)), pico_storage_type_dec, &var_value, sizeof(var_value));
	}

	bool save_str(const char *var_name, const char *var_value) {
		if(!var_name_valid(var_name) || var_value == nullptr) return false;

		uint16_t key_size = static_cast<uint16_t>(strlen(var_name));
		uint32_t data_size = static_cast<uint32_t>(strlen(var_value));
		if(key_size >= STORAGE_VAR_NAME_BUF_SIZE) return false;
		if(sizeof(pico_storage_record) + key_size + data_size + 1u >
		   STORAGE_FLASH_SIZE - sizeof(pico_storage_header)) return false;

		uint32_t offset = 0;
		pico_storage_record record;
		if(pico_find_record(var_name, &offset, &record) &&
		   record.type == pico_storage_type_str &&
		   record.data_size == data_size) {
			const uint8_t *storage = pico_storage_flash();
			const uint8_t *data = storage + offset + sizeof(pico_storage_record) + record.key_size;
			if(pico_checksum(var_name, record.key_size, data, record.data_size) == record.checksum && memcmp(data, var_value, data_size) == 0) {
				return true;
			}
		}

		return pico_rewrite(0xFFFFFFFFu, nullptr, var_name, key_size, pico_storage_type_str, var_value, data_size);
	}

	void list(void) {
		if(!pico_storage_ready()) return;
		const uint8_t *storage = pico_storage_flash();
		const pico_storage_header *header =
			reinterpret_cast<const pico_storage_header *>(storage);
		if(!pico_header_valid(header)) {
			printf("Storage is empty or not initialized\n");
			return;
		}

		printf("Name            Ty Value\n");
		uint32_t position = sizeof(pico_storage_header);
		while(position + sizeof(pico_storage_record) <= header->used) {
			const pico_storage_record *record = reinterpret_cast<const pico_storage_record *>(storage + position);
			if(record->magic != pico_storage_record_magic) break;
			uint32_t record_size = align4(sizeof(pico_storage_record) + record->key_size + record->data_size);
			if(record_size == 0 || position + record_size > header->used || position + record_size > STORAGE_FLASH_SIZE) break;

			const uint8_t *key = storage + position + sizeof(pico_storage_record);
			const uint8_t *data = key + record->key_size;
			printf("%-15.*s ", record->key_size, key);
			if(record->type == pico_storage_type_dec && record->data_size == sizeof(uint32_t)) {
				uint32_t value;
				memcpy(&value, data, sizeof(value));
				printf("%02X %" PRIu32 "\n", record->type, value);
			}
			else if(record->type == pico_storage_type_str) {
				printf("%02X ", record->type);
				for(uint32_t i = 0; i < record->data_size && i < 40; i++) {
					putchar(data[i]);
				}
				putchar('\n');
			}
			else {
				printf("%02X <invalid>\n", record->type);
			}
			position += record_size;
		}
	}
#elif WIN32 || WIN64 || __linux__
	void init(void) {
		LOGI("%s", __func__);
		try {
			std::filesystem::create_directories(STORAGE_FOLDER);
		}
		catch(const std::filesystem::filesystem_error &error) {
			LOGE("Can't create the folder %s: %s", STORAGE_FOLDER, error.what());
		}
	}

	static bool var_name_valid(const char * var_name) {
		if(var_name == nullptr) return false;

		size_t length = strlen(var_name);
		if(length == 0 || length >= STORAGE_VAR_NAME_BUF_SIZE) return false;

		for(size_t i = 0; i < length; i++) {
			unsigned char character = static_cast<unsigned char>(var_name[i]);
			if(character < 32 || character == '/' || character == '\\' ||
			   character == ':' || character == '*' || character == '?' ||
			   character == '"' || character == '<' || character == '>' || character == '|') {
				return false;
			}
		}

		if(strcmp(var_name, ".") == 0 || strcmp(var_name, "..") == 0) return false;
		if(var_name[length - 1] == '.' || var_name[length - 1] == ' ') return false;
		return true;
	}

	static std::filesystem::path path_get(const char * var_name) {
		std::filesystem::path path = std::filesystem::path(STORAGE_FOLDER) / (std::string(var_name) + ".txt");
		return path;
	}

	bool exists(const char * var_name) {
		if(!var_name_valid(var_name)) return false;

		try {
			return std::filesystem::is_regular_file(path_get(var_name));
		}
		catch(const std::filesystem::filesystem_error &error) {
			LOGE("Can't check the variable %s: %s", var_name, error.what());
			return false;
		}
	}

	bool remove(const char * var_name) {
		if(!var_name_valid(var_name)) return false;

		try {
			if(!std::filesystem::is_regular_file(path_get(var_name))) return false;
			return std::filesystem::remove(path_get(var_name));
		}
		catch(const std::filesystem::filesystem_error &error) {
			LOGE("Can't delete the variable %s: %s", var_name, error.what());
			return false;
		}
	}

	bool remove_all(void) {
		try {
			std::filesystem::path folder(STORAGE_FOLDER);
			if(!std::filesystem::exists(folder)) return true;
			if(!std::filesystem::is_directory(folder)) return false;

			bool success = true;
			for(const auto &entry : std::filesystem::directory_iterator(folder)) {
				if(!entry.is_regular_file() || entry.path().extension() != ".txt") continue;
				if(!std::filesystem::remove(entry.path())) success = false;
			}
			return success;
		}
		catch(const std::filesystem::filesystem_error &error) {
			LOGE("Can't delete all the variables: %s", error.what());
			return false;
		}
	}

	bool load_dec(const char * var_name, uint32_t * var_value, uint32_t default_value) {
		if(!var_name_valid(var_name)) return false;
		if(var_value == nullptr) return false;

		*var_value = default_value;

		FILE *file = fopen(path_get(var_name).string().c_str(), "rb");
		if(file == nullptr) return false;

		char buffer[32] = {0};
		size_t bytes_read = fread(buffer, 1, sizeof(buffer) - 1, file);
		int read_error = ferror(file);
		bool too_long = bytes_read == sizeof(buffer) - 1 && fgetc(file) != EOF;
		int close_error = fclose(file);
		if(read_error != 0 || too_long || close_error != 0) return false;

		buffer[bytes_read] = '\0';
		uint32_t value = 0;
		const char *end = buffer + bytes_read;
		auto result = std::from_chars(buffer, end, value);
		if(result.ec != std::errc{} || result.ptr != end) return false;

		*var_value = value;
		return true;
	}

	bool load_str(const char * var_name, char * var_value, size_t buffer_size) {
		if(!var_name_valid(var_name)) return false;
		if(var_value == nullptr) return false;
		if(buffer_size == 0) return false;

		var_value[0] = '\0';

		FILE *file = fopen(path_get(var_name).string().c_str(), "rb");
		if(file == nullptr) return false;

		size_t bytes_read = fread(var_value, 1, buffer_size - 1, file);
		int read_error = ferror(file);
		bool too_long = bytes_read == buffer_size - 1 && fgetc(file) != EOF;
		int close_error = fclose(file);
		if(read_error != 0 || too_long || close_error != 0) return false;

		var_value[bytes_read] = '\0';

		return true;
	}

	bool save_dec(const char * var_name, uint32_t var_value) {
		if(!var_name_valid(var_name)) return false;

		char buffer[32] = {0};
		auto result = std::to_chars(buffer, buffer + sizeof(buffer) - 1, var_value);
		if(result.ec != std::errc{}) return false;

		std::filesystem::path path = path_get(var_name);
		FILE *file = fopen(path.string().c_str(), "wb");
		if(file == nullptr) return false;

		size_t length = static_cast<size_t>(result.ptr - buffer);
		bool success = length == 0 || fwrite(buffer, 1, length, file) == length;
		if(ferror(file) != 0) success = false;
		if(fclose(file) != 0) success = false;

		return success;
	}

	bool save_str(const char * var_name, const char * var_value) {
		if(!var_name_valid(var_name)) return false;
		if(var_value == nullptr) return false;

		std::filesystem::path path = path_get(var_name);
		FILE *file = fopen(path.string().c_str(), "wb");
		if(file == nullptr) return false;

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
				const std::string name = entry.path().stem().string();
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
			LOGE("Can't open the folder %s: %s", STORAGE_FOLDER, error.what());
		}
	}
#endif

}

#endif
