idf_component_register(SRCS "main.c"
                            "input_processor.c"
                            "rgb_control.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES bsp
                                     command_parser
                                     event_log)
