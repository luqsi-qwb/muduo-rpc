#include "../include/buffer.h"
#include <sys/uio.h>
#include <unistd.h>


Buffer::~Buffer() {}

size_t Buffer::readFd(int fd, int *savedErrno) {
  char extrabuf[65536]; //栈上额外的缓冲区
  struct iovec vec[2];
  const size_t writeable = writeableBytes();

  vec[0].iov_base = begin() + writerIndex_;
  vec[0].iov_len = writeable;
  vec[1].iov_base = extrabuf;
  vec[1].iov_len = sizeof extrabuf;

  const int iovcnt = (writeable < sizeof extrabuf) ? 2 : 1;
  const ssize_t n = ::readv(fd, vec, iovcnt);
  if (n < 0) {
    *savedErrno = errno;
  } else if (static_cast<size_t>(n) <= writeable) {
    writerIndex_ += n;
  } else {
    writerIndex_ = buffer_.size();
    append(extrabuf, n - writeable);
  }
  return n;
}

size_t Buffer::writeFd(int fd, int *savedErrno) {
  //进行数据的写入
  ssize_t n = write(fd, peek(), readableBytes());
  if (n < 0) {
    *savedErrno = errno;
  }
  return n;
}