idf_component_register(SRCS "main.c"
                    	INCLUDE_DIRS "."
			REQUIRES relej wifi_manager http_client services nvs)
