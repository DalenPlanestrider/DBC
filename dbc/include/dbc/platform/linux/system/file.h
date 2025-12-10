#ifndef DBC_LINUX_FILE_H
#define DBC_LINUX_FILE_H

#include "dbc/file.h"

/** Convert a file into a Linux file descriptor
 * @param file The file to convert
 * @return The file descriptor
 */
static inline int dbc_fileToSystemHandle(DBCOptFile file) {
    if (file.code == ERR_SUCCESS) {
        return file.data.fd;
    }
    else {
        return -1;
    }
}

#endif //DBC_LINUX_FILE_H
