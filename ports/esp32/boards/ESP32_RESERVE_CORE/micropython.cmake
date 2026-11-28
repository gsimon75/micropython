add_library(usermod_inter_cpu_irq INTERFACE)

target_sources(usermod_inter_cpu_irq INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}/inter_cpu_irq.c
)

target_include_directories(usermod_inter_cpu_irq INTERFACE
    ${CMAKE_CURRENT_LIST_DIR}
)

target_link_libraries(usermod INTERFACE usermod_inter_cpu_irq)

