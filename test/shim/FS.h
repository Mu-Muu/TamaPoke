// Shim de File (FS.h): los ficheros estan en la tarjeta de mentira de SD_MMC.h
#pragma once
#include <memory>
#include "Arduino.h"

#define FILE_READ "r"
#define FILE_WRITE "w"
#define FILE_APPEND "a"

struct MockFile;
class File {
public:
  File() {}
  explicit File(std::shared_ptr<MockFile> p) : p_(p) {}
  operator bool() const { return (bool)p_; }
  size_t write(const uint8_t *src, size_t n);
  size_t read(uint8_t *dst, size_t n);
  bool seek(uint32_t pos);
  size_t size() const;
  void close();
  bool isDirectory() const;
  const char *name() const;
  File openNextFile();

private:
  std::shared_ptr<MockFile> p_;
};
