#include "_config/_config.h"
#if COMPONENT_STORAGE
#include <cstdio>
#include <cstring>
#include <string>
#if defined(_WIN32) || defined(__linux__)
#include <filesystem>
#endif
#include "storage.h"
#include "_config/storage_config.h"

#if ESP_PLATFORM

#elif PICO_RP2040 || PICO_RP2350

#elif WIN32 || WIN64
	// #include <filesystem>
#elif __linux__
	// #include <filesystem>
#endif

namespace storage {
	
	void init(void) {
		LOGI("%s", __func__);
	}

	void path_get(const char * var_name, char * path) {
		snprintf(path, STORAGE_PATH_SIZE, "%s/%s.txt", STORAGE_FOLDER, var_name);
		LOGI("%s(var_name=%s) -> %s", __func__, var_name, path);
	}

	bool var_exists(const char * var_name) {
		if(var_name == nullptr) 		return false;

		char path[STORAGE_VAR_NAME_BUF_SIZE+10] = {0};
		path_get(var_name, path);

		FILE *file = fopen(path, "rb");
		if(file == nullptr) 			return false;
		fclose(file);
		return true;
	}

	bool var_load(const char * var_name, char * var_value, size_t buffer_size) {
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

	bool var_save(const char * var_name, const char * var_value) {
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

	void var_list(void) {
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
}

#endif
