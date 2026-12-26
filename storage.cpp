#include "_config/_config.h"
#if COMPONENT_STORAGE
#include <cstdio>
#include <cstring>
#include <string>
#include "storage.h"
#include "_config/storage_config.h"

#if ESP_PLATFORM

#elif PICO_RP2040 || PICO_RP2350

#elif WIN32 || WIN64
	
#elif __linux__

#endif

namespace storage {
	
	void init(void) {
		LOGI("%s", __func__);
		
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
		LOGI("%s(name=%s, default_value=%" PRIu8 ")", __func__, name, default_value);
		return default_value;
	}
}

#endif
