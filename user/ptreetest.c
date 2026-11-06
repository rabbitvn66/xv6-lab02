// user/ptreetest.c
// Kiểm thử system call ptree(): buf không hợp lệ, max <= 0, max < số tiến trình thực tế.
// Mỗi ca in ra giá trị trả về, giá trị kỳ vọng và PASS/FAIL.

#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"
#include "kernel/ptree.h"
#include "user/user.h"

#define GUARD 4                    // số phần tử đệm phía sau để phát hiện ghi tràn
#define NCHILD 3                   // số tiến trình con tạo thêm cho Test 3
#define MAGIC ((int)0xABABABAB)    // giá trị điền sẵn vào buf (memset 0xAB)

// Mảng toàn cục (bss): stack user của xv6 chỉ 4096 byte.
static struct ptreeinfo buf[NPROC + GUARD];
static int failures;
int main(int argc, char *argv[]);

static void
check(int ok)
{
  if (ok) {
    printf("PASS\n");
  } else {
    printf("FAIL\n");
    failures++;
  }
}

static void
fill_magic(void)
{
  memset(buf, 0xAB, sizeof(buf));
}

// Test 1: buf không hợp lệ -> phải trả về -1
static void
test_invalid_buf(void)
{
  int r;

  printf("[Test 1] buf khong hop le\n");

  r = ptree(0, 8);
  printf("  ptree(NULL, 8)                 = %d (ky vong -1): ", r);
  check(r == -1);

  r = ptree((struct ptreeinfo *)(uint64)0xFFFFFFFFFF000000, 8);
  printf("  ptree(dia chi ngoai MAXVA, 8)  = %d (ky vong -1): ", r);
  check(r == -1);

  r = ptree((struct ptreeinfo *)(uint64)main, 8);
  printf("  ptree(trang code chi doc, 8)   = %d (ky vong -1): ", r);
  check(r == -1);
}

// Test 2: max <= 0 -> phải trả về -1
static void
test_invalid_max(void)
{
  int r;

  printf("[Test 2] max <= 0\n");

  r = ptree(buf, 0);
  printf("  ptree(buf, 0)                  = %d (ky vong -1): ", r);
  check(r == -1);

  r = ptree(buf, -1);
  printf("  ptree(buf, -1)                 = %d (ky vong -1): ", r);
  check(r == -1);
}

// Test 3: số tiến trình thực tế > max -> chỉ ghi đúng max phần tử, không tràn bộ đệm
static void
test_max_smaller(void)
{
  int i, r, total, max;
  int maxes[3];

  printf("[Test 3] so tien trinh thuc te > max\n");

  // Tạo thêm tiến trình con để chắc chắn có nhiều tiến trình.
  for (i = 0; i < NCHILD; i++) {
    int pid = fork();
    if (pid < 0) {
      printf("  fork failed\n");
      failures++;
      break;
    }
    if (pid == 0) {
      sleep(30);
      exit(0);
    }
  }

  fill_magic();
  total = ptree(buf, NPROC + GUARD);
  printf("  ptree(buf, %d) tra ve %d tien trinh (ky vong >= 4 va <= %d): ",
         NPROC + GUARD, total, NPROC);
  check(total >= 4 && total <= NPROC);

  maxes[0] = 1;
  maxes[1] = 2;
  maxes[2] = total - 1;

  for (i = 0; i < 3; i++) {
    max = maxes[i];
    if (max < 1 || max >= total)
      continue;
    fill_magic();
    r = ptree(buf, max);
    printf("  ptree(buf, %d) = %d (ky vong %d): ", max, r, max);
    check(r == max);
    printf("  buf[%d] khong bi ghi de (guard): ", max);
    check(buf[max].pid == MAGIC);
    printf("  buf[0].pid hop le (> 0): ");
    check(buf[0].pid > 0);
  }

  for (i = 0; i < NCHILD; i++)
    wait(0);
}

int
main(int argc, char *argv[])
{
  failures = 0;
  test_invalid_buf();
  test_invalid_max();
  test_max_smaller();
 
  if (failures == 0)
    printf("ptreetest: ALL PASS\n");
  else
    printf("ptreetest: %d FAILED\n", failures);
  exit(failures ? 1 : 0);
}