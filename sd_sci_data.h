/**
 * @project   AURA-1 / AURA-2 / SONET
 * @brief     Scientific Data SD Card Interface
 * * ==============================================================================
 * ТЕХНИЧЕСКОЕ ЗАДАНИЕ:
 * ==============================================================================
 * Модуль для чтения/записи научных данных на SD.
 * Комментарии к коду на англ. языке.
 * Модуль включает следующие функции:
 * * 1. SDstartRecording(int dir_name, int filename, char* data, int num_bytes, FIL** descriptor)
 * Проверяет наличие в корневом каталоге директории с этим именем (директории имеют только циферные имена).
 * Если ее нет, создает. Внутри директории dir_name открывает для записи новый файл с именем filename
 * (файлы имеют циферные имена UNIX_TIME. В основном имени файла 7 разрядов, в расширении - три разряда).
 * Записывает в файл данные с указателя data в объеме num_bytes. Возвращает дескриптор файла через параметр.
 * * 2. SDcontinueRecording(FIL* descriptor, char* data, int num_bytes)
 * Дописывает в файл данные с указателя data в объеме num_bytes по дескриптору descriptor.
 * * 3. SDstopRecording(FIL* descriptor)
 * Закрывает файл descriptor.
 * * 4. SDstartReading(int dir_name, int filename, char* data, int num_bytes, FIL** descriptor)
 * Внутри директории dir_name открывает для чтения файл с именем filename.
 * Вычитывает данные из файла с нулевой позиции. Переносит по указателю data в кол-во num_bytes.
 * Возвращает дескриптор файла через параметр.
 * * 5. SDcontinueReading(FIL* descriptor, char* data, int num_bytes, int pos)
 * Продолжает вычитывание данных из файла с позиции pos. Переносит по указателю data в кол-во num_bytes.
 * * 6. SDremove(int dir_name, int filename)
 * Удаляет файл.
 * * 7. SDgenerateListing4dir(int dir_name)
 * Генерирует файл listing, в котором в бинарном формате перечисляются все файлы данной директории
 * {filename (32 bit), filesize (32 bit)}. LittleEndian. Без заголовков.
 * Файл [пере]записывает в эту же директорию.
 * * 8. SDgenerateListingRoot()
 * Генерирует файл listing, в котором в бинарном формате перечисляются все директории корневой директории. Формат тот же.
 * * 9. SDopenListing(int dir_name, uint32_t* size, FIL** descriptor)
 * Возвращает через параметр размер листинга (в байтах) из соответствующей директории.
 * Если dir_name == 0, то - из корневого каталога.
 * Возвращает через параметр дескриптор файла-листинга через указатель.
 * * 10. SDremoveAllDirs()
 * Удаляет все директории с файлами.
 * * Для чтения листинга будем использовать SDcontinueReading
 * Сгенерировать также SDlibTest()
 * Директории не удаляем.
 * Каждая функция при необходимости:
 * - При возникновении ошибки возвращает ее отрицательный код.
 * - Дескрипторы - это 32-битные указатели на объект структуры FIL
 * - Избегать использования sprintf, printf. Нет DDR. Мало памяти.
 * ==============================================================================
 */

#ifndef SD_SCI_DATA_H
#define SD_SCI_DATA_H

#include "ff.h"
#include "xil_types.h"

/* Error Codes */
#define SD_OK                    0
#define SD_ERR_FILE_SYS         -1  /* FatFs API error */
#define SD_ERR_NO_SPACE         -2  /* Insufficient free space */
#define SD_ERR_DIR_FULL         -3  /* Directory has >= 65530 files */
#define SD_ERR_NOT_FOUND        -4  /* File/Dir not found */
#define SD_ERR_IO               -5  /* Read/Write size mismatch */
#define SD_ERR_NO_DESC          -6  /* No free FIL descriptors in memory pool */
#define SD_ERR_INVALID_PARAM    -7  /* Null pointer or invalid argument */

#define SD_LOGICAL_DRIVE        "0:/"
#define MAX_FILES_PER_DIR       65530
#define MAX_OPEN_FILES          5

/* Listing item structure (8 bytes, Little Endian inherently on ARM) */
typedef struct {
    uint32_t name_val; /* Directory name or File name (Unix Time) */
    uint32_t size_val; /* File size (0 for directories) */
} SD_ListingItem_t;

/* --- API Prototypes --- */

int SDstartRecording(uint32_t dir_name, uint32_t filename, char* data, uint32_t num_bytes, FIL** descriptor);
int SDcontinueRecording(FIL* descriptor, char* data, uint32_t num_bytes);
int SDstopRecording(FIL* descriptor);

int SDstartReading(uint32_t dir_name, uint32_t filename, char* data, uint32_t num_bytes, FIL** descriptor);
int SDcontinueReading(FIL* descriptor, char* data, uint32_t num_bytes, uint32_t pos, uint32_t* bytes_read);

int SDremove(uint32_t dir_name, uint32_t filename);

int SDgenerateListing4dir(uint32_t dir_name);
int SDgenerateListingRoot(void);
int SDopenListing(uint32_t dir_name, uint32_t* size, FIL** descriptor);

int SDremoveAllDirs(void);
int SDgetFreeSpace(uint32_t* mb_free);

void SDlibTest(void);
/**
 * @brief Generates a test file with an increasing u32 pattern.
 * * @param dir_name    Directory name (created if not exists)
 * @param filename    File name
 * @param total_bytes Total size of the file to generate
 * @param increment   Step value for the increasing u32 pattern
 * @return int        SD_OK (0) on success, or negative error code
 */
int SDcreatePatternFile(uint32_t dir_name, uint32_t filename, uint32_t total_bytes, uint32_t increment);
void SDprintFileSystemContents(void);
#endif /* SD_SCI_DATA_H */
