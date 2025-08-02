/**
 * @file main.c
 * @brief Dreamseeker ad patcher: reduces ad waiting time in dreamseeker.exe.
 * @author Krayk
 * @details
 * Console tool for patching Dreamseeker client binaries (v516+).
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

/**
 * @brief Table element: dreamseeker version and its patch offset.
 */
typedef struct {
  const char *version;  ///< dreamseeker version
  size_t offset;        ///< offset in file
} VersionOffsetMap;

/**
 * @brief Table of supported dreamseeker versions and patch offsets.
 *
 * Sorted by version for bsearch.
 */
const VersionOffsetMap version_table[] = {
    {"516.1649", 0x27FBF}, {"516.1650", 0x27FBF}, {"516.1651", 0x27FBF},
    {"516.1652", 0x27FBF}, {"516.1653", 0x27FCF}, {"516.1654", 0x27FCF},
    {"516.1655", 0x27FCF}, {"516.1656", 0x27FCF}, {"516.1657", 0x27FCF},
    {"516.1658", 0x27FCF}, {"516.1659", 0x27FCF}, {"516.1660", 0x27FDF},
    {"516.1661", 0x27FDF}, {"516.1662", 0x27FDF}, {"516.1663", 0x27FDF},
    {"516.1664", 0x27FDF}, {"516.1665", 0x2807F}, {"516.1666", 0x2807F},
};

/**
 * @brief Number of supported versions in the table.
 */
#define VERSION_TABLE_SIZE (sizeof(version_table) / sizeof(version_table[0]))

/**
 * @brief Pattern of ad (original code to patch).
 * @note
 *   In the future, it may be necessary to create a separate table of
 *   patterns and replacements for each major version of Dreamseeker,
 *   if the bytecode structure changes.
 */
const unsigned char PATTERN_AD[] = {0x8B, 0x86, 0x00, 0x03, 0x00, 0x00};

/**
 * @brief Replacement code (0 seconds wait).
 * @note
 *   See @ref PATTERN_AD for pattern. To support future Dreamseeker updates,
 *   consider extracting patterns and replacements into a versioned table.
 */
const unsigned char REPLACE_AD[] = {0xB8, 0x00, 0x00, 0x00, 0x00, 0x90};

/**
 * @brief Replacement code (5 seconds wait, alternative).
 * @note
 *   See @ref PATTERN_AD for pattern. To support future Dreamseeker updates,
 *   consider extracting patterns and replacements into a versioned table.
 */
// const unsigned char REPLACE_AD[] = {0xB8, 0x05, 0x00, 0x00, 0x00, 0x90};

/**
 * @brief Length in bytes of the pattern.
 */
const size_t PATTERN_AD_LEN = sizeof(PATTERN_AD);

/**
 * @brief Extracts version string from file.
 *
 * @param filename Path to executable.
 * @return Version string. Must be freed after use.
 */
char *get_version(const char *filename);

/**
 * @brief Compares two VersionOffsetMap by version string.
 */
int cmp_ver(const void *a, const void *b);

/**
 * @brief Checks if file is a dreamseeker executable.
 *
 * @param filename Path to executable.
 * @return 1 if dreamseeker, 0 otherwise.
 */
int is_file_dream_seeker(const char *filename);

/**
 * @brief Finds and patches all occurrences of a pattern in buffer.
 *
 * @param buffer File buffer.
 * @param filesize Buffer length.
 * @param pattern Pattern to find.
 * @param replace Bytes to write.
 * @param pattern_len Pattern length.
 * @return Number of patch occurrences.
 */
int patch_all_occurrences(unsigned char *buffer, size_t filesize,
                          const unsigned char *pattern,
                          const unsigned char *replace, size_t pattern_len);

/**
 * @brief Patches at given offset in buffer.
 *
 * @param buffer File buffer.
 * @param filesize Buffer length.
 * @param offset Offset for patching.
 * @param pattern Pattern to find.
 * @param replace Bytes to write.
 * @param pattern_len Pattern length.
 * @return 1 if patched, 2 if already patched, 0 if not found.
 */
int patch_at_offset(unsigned char *buffer, size_t filesize, size_t offset,
                    const unsigned char *pattern, const unsigned char *replace,
                    size_t pattern_len);

/**
 * @brief Loads entire file into buffer.
 *
 * @param filepath Path to file.
 * @param out_size Output: size of file.
 * @return Allocated buffer, must free() after use.
 */
unsigned char *load_file_to_buffer(const char *filepath, size_t *out_size);

/**
 * @brief Saves buffer to file.
 *
 * @param filepath Path to file.
 * @param buffer Data to save.
 * @param size Size of data.
 * @return 1 if all ok, 0 on error.
 */
int save_buffer_to_file(const char *filepath, unsigned char *buffer,
                        size_t size);

/**
 * @brief Asks user yes/no.
 *
 * @param prompt Text to show.
 * @return 1 for yes/y, 0 for no/n.
 */
int ask_user_yes_no(const char *prompt);

/**
 * @brief Finds and patches all occurrences of a pattern in buffer using the
 * Boyer-Moore-Horspool algorithm.
 *
 * @param buffer File buffer.
 * @param filesize Buffer length.
 * @param pattern Pattern to find.
 * @param replace Bytes to write.
 * @param pattern_len Pattern length.
 * @return Number of patched occurrences.
 */
int patch_all_occurrences_bmh(unsigned char *buffer, size_t filesize,
                              const unsigned char *pattern,
                              const unsigned char *replace, size_t pattern_len);

/**
 * @brief Checks if a file exists and can be opened for reading.
 *
 * @param filepath Path to file.
 * @return 1 if file exists and can be opened, 0 otherwise.
 */
inline int is_file_exists(const char *filepath);

/**
 * @brief Program entry point.
 *
 * - Asks user for path to dreamseeker.exe;
 * - Detects version and patches known ad pattern;
 * - Falls back to heuristic patching if needed.
 *
 * @return 0 on success, error code otherwise.
 */
int main(void) {
  printf("Dreamseeker ad patcher. Supported version 516 or later (maybe)\n");
  const char path[16] = "dreamseeker.exe";

  if (!is_file_exists(path)) {
    printf(
        "Error: %s not found in patcher start directory!\n"
        "Move patcher file to dreamseeker.exe directory and open it or "
        "open CMD from dreamseeker.exe directory and start patcher.",
        path);
    getchar();
    return 3;
  }

  if (!is_file_dream_seeker(path)) {
    printf("Error: File is not a dreamseeker");
    getchar();
    return 2;
  }

  char *version = get_version(path);
  if (version) {
    printf("Detected dreamseeker version: %s\n", version);
  } else {
    printf("Error: Could not determine dreamseeker version!\n");
    free(version);
    getchar();
    return 2;
  }

  VersionOffsetMap key = {version, 0};
  VersionOffsetMap *found =
      (VersionOffsetMap *)bsearch(&key, version_table, VERSION_TABLE_SIZE,
                                  sizeof(VersionOffsetMap), cmp_ver);

  int patched = 0;
  size_t filesize = 0;
  unsigned char *buffer = load_file_to_buffer(path, &filesize);
  if (!buffer) {
    getchar();
    return 3;
  }

  if (found) {
    size_t patch_offset = found->offset;
    int patch_res = patch_at_offset(buffer, filesize, patch_offset, PATTERN_AD,
                                    REPLACE_AD, PATTERN_AD_LEN);

    if (patch_res == 2) {
      printf("Already patched at offset 0x%lX\n", (unsigned long)patch_offset);
      patched = 1;
    } else if (patch_res == 1) {
      printf("Patched at offset 0x%lX\n", (unsigned long)patch_offset);
      save_buffer_to_file(path, buffer, filesize);
      printf("Patching done. Patched 1 occurrence.\n");
      patched = 1;
    } else if (patch_res == 0) {
      printf("Pattern not found at offset 0x%lX\n",
             (unsigned long)patch_offset);
    }
  } else {  // version not in patch table, try last ver?
    char prompt[256];
    snprintf(prompt, sizeof(prompt),
             "Your dreamseeker version was not found in the patch table.\n"
             "Would you like to try patching using the offset from the latest "
             "supported version (%s)? (y/n): ",
             version_table[VERSION_TABLE_SIZE - 1].version);
    if (ask_user_yes_no(prompt)) {
      VersionOffsetMap *latest =
          (VersionOffsetMap *)&version_table[VERSION_TABLE_SIZE - 1];
      size_t patch_offset = latest->offset;
      int patch_res = patch_at_offset(buffer, filesize, patch_offset,
                                      PATTERN_AD, REPLACE_AD, PATTERN_AD_LEN);
      if (patch_res == 2) {
        printf("Already patched at offset 0x%lX\n",
               (unsigned long)patch_offset);
        patched = 1;
      } else if (patch_res == 1) {
        printf("Patch successful at offset 0x%lX (from %s)\n",
               (unsigned long)patch_offset, latest->version);
        save_buffer_to_file(path, buffer, filesize);
        printf("Patching done. Patched 1 occurrence.\n");
        patched = 1;
      } else {
        printf("Pattern not found at offset 0x%lX (from %s)\n",
               (unsigned long)patch_offset, latest->version);
      }
    }
  }

  // not patcher from table, try patch all founded patterns
  if (!patched) {
    if (ask_user_yes_no(
            "Would you like to search and patch ALL occurrences of the ad "
            "pattern? This action can break dreamseeker. (y/n): ")) {
      char bak_path[32];
      snprintf(bak_path, sizeof(bak_path), "%s.bak", path);
      if (save_buffer_to_file(bak_path, buffer, filesize)) {
        printf("Backup created: %s\n", bak_path);
      } else {
        printf("Warning: failed to create backup at %s!\n", bak_path);
      }
      int cnt = patch_all_occurrences_bmh(buffer, filesize, PATTERN_AD,
                                          REPLACE_AD, PATTERN_AD_LEN);
      if (cnt > 0) {
        save_buffer_to_file(path, buffer, filesize);
        printf("Patching done. Patched %d occurrence(s).\n", cnt);
      }
    }
  }

  free(buffer);
  free(version);
  printf("Press enter to exit");
  getchar();
  return 0;
}

char *get_version(const char *filename) {
  DWORD dummy;
  DWORD size = GetFileVersionInfoSizeA(filename, &dummy);
  if (!size) {
    return NULL;
  }

  void *data = malloc(size);
  if (!data) {
    return NULL;
  }

  if (!GetFileVersionInfoA(filename, 0, size, data)) {
    printf("Version info: error reading info.\n");
    free(data);
    return NULL;
  }

  VS_FIXEDFILEINFO *ver = NULL;
  UINT ver_len = 0;
  char *result = NULL;
  if (VerQueryValueA(data, "\\", (LPVOID *)&ver, &ver_len) && ver) {
    result = (char *)malloc(32);
    sprintf(result, "%d.%d", HIWORD(ver->dwFileVersionLS),
            LOWORD(ver->dwFileVersionLS));
  }
  free(data);
  return result;
}

int cmp_ver(const void *a, const void *b) {
  const VersionOffsetMap *va = (const VersionOffsetMap *)a;
  const VersionOffsetMap *vb = (const VersionOffsetMap *)b;
  return strcmp(va->version, vb->version);
}

int is_file_dream_seeker(const char *filename) {
  DWORD dummy;
  DWORD size = GetFileVersionInfoSizeA(filename, &dummy);
  if (!size) return 0;
  void *data = malloc(size);
  if (!data) return 0;

  if (!GetFileVersionInfoA(filename, 0, size, data)) {
    free(data);
    return 0;
  }

  struct LANGANDCODEPAGE {
    WORD wLanguage;
    WORD wCodePage;
  } *lpTranslate;
  UINT cbTranslate = 0;

  if (!VerQueryValueA(data, "\\VarFileInfo\\Translation",
                      (LPVOID *)&lpTranslate, &cbTranslate) ||
      !cbTranslate) {
    free(data);
    return 0;
  }

  char querystr[128];
  char *value = NULL;
  UINT sizeval;
  int is_match = 0;

  // check by ProductName
  sprintf(querystr, "\\StringFileInfo\\%04x%04x\\ProductName",
          lpTranslate->wLanguage, lpTranslate->wCodePage);
  value = NULL;
  if (VerQueryValueA(data, querystr, (LPVOID *)&value, &sizeval) && value &&
      sizeval > 0) {
    if (strcmp(value, "Dream Seeker") == 0) is_match = 1;
  }

  // check by FileDescription
  if (!is_match) {
    sprintf(querystr, "\\StringFileInfo\\%04x%04x\\FileDescription",
            lpTranslate->wLanguage, lpTranslate->wCodePage);
    if (VerQueryValueA(data, querystr, (LPVOID *)&value, &sizeval) && value &&
        sizeval > 0) {
      if (strcmp(value, "Dream Seeker") == 0) is_match = 1;
    }
  }

  free(data);
  return is_match;
}

int ask_user_yes_no(const char *prompt) {
  printf("%s", prompt);
  char ans[16] = {0};
  if (!fgets(ans, sizeof(ans), stdin)) return 0;
  return (ans[0] == 'Y' || ans[0] == 'y');
}

int patch_at_offset(unsigned char *buffer, size_t filesize, size_t offset,
                    const unsigned char *pattern, const unsigned char *replace,
                    size_t pattern_len) {
  if (offset + pattern_len > filesize) return 0;
  if (memcmp(buffer + offset, replace, pattern_len) == 0) {
    return 2;  // already patched
  } else if (memcmp(buffer + offset, pattern, pattern_len) == 0) {
    memcpy(buffer + offset, replace, pattern_len);
    return 1;  // successfully patched
  }
  return 0;  // pattern not found
}

int save_buffer_to_file(const char *filepath, unsigned char *buffer,
                        size_t size) {
  FILE *f = fopen(filepath, "wb");
  if (!f) {
    printf("Failed to open file for writing: %s\n", filepath);
    return 0;
  }
  rewind(f);
  size_t written = fwrite(buffer, 1, size, f);
  fclose(f);
  if (written != size) {
    printf("Failed to write all data!\n");
    return 0;
  }
  return 1;
}

unsigned char *load_file_to_buffer(const char *filepath, size_t *out_size) {
  FILE *f = fopen(filepath, "rb");
  if (!f) {
    printf(
        "Error: exe path didn't exist\n"
        "Start patcher from directory where dreamseeker.exe exists!");
    *out_size = 0;
    return NULL;
  }
  fseek(f, 0, SEEK_END);
  long filesize = ftell(f);
  if (filesize < 0) {
    printf("Failed to get file size!\n");
    *out_size = 0;
    fclose(f);
    return NULL;
  }
  rewind(f);
  unsigned char *buffer = (unsigned char *)malloc(filesize);
  if (!buffer) {
    printf("Out of memory!\n");
    fclose(f);
    *out_size = 0;
    return NULL;
  }
  if (fread(buffer, 1, filesize, f) != (size_t)filesize) {
    printf("Failed to read file!\n");
    free(buffer);
    fclose(f);
    *out_size = 0;
    return NULL;
  }
  fclose(f);
  *out_size = (size_t)filesize;
  return buffer;
}

int patch_all_occurrences_bmh(unsigned char *buffer, size_t filesize,
                              const unsigned char *pattern,
                              const unsigned char *replace,
                              size_t pattern_len) {
  if (pattern_len == 0 || filesize < pattern_len) return 0;
  int cnt = 0;
  size_t skip[256];
  for (size_t i = 0; i < 256; ++i) skip[i] = pattern_len;
  for (size_t i = 0; i < pattern_len - 1; ++i)
    skip[pattern[i]] = pattern_len - i - 1;

  size_t pos = 0;
  while (pos <= filesize - pattern_len) {
    if (memcmp(buffer + pos, pattern, pattern_len) == 0) {
      memcpy(buffer + pos, replace, pattern_len);
      printf("Patched at offset 0x%lX\n", (unsigned long)pos);
      cnt++;
      pos += pattern_len;
    } else {
      pos += skip[buffer[pos + pattern_len - 1]];
    }
  }
  if (!cnt) printf("Pattern not found anywhere in the file.\n");
  return cnt;
}

inline int is_file_exists(const char *filepath) {
  FILE *f = fopen(filepath, "rb");
  if (!f) return 0;
  fclose(f);
  return 1;
}
