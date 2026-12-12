add_library(aic STATIC)

target_sources(aic
  PRIVATE
    utils.c
    linked_list.c
    sort.c
    # aic:sources
  PUBLIC
    FILE_SET HEADERS
    BASE_DIRS ${PROJECT_SOURCE_DIR}/include
    FILES
      ${PROJECT_SOURCE_DIR}/include/utils.h
      ${PROJECT_SOURCE_DIR}/include/linked_list.h
      ${PROJECT_SOURCE_DIR}/include/sort.h
      # aic:headers
)

# aic:modules
