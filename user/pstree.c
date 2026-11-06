#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/param.h"   // NPROC
#include "kernel/ptree.h"   // struct ptreeinfo
#include "user/user.h"

// Dùng mảng toàn cục (bss) thay vì mảng cục bộ vì stack của xv6 chỉ 1 trang (4096 byte).
static struct ptreeinfo list[NPROC];
static int visited[NPROC];
static int n;

// Thứ tự phải khớp enum procstate trong kernel/proc.h
static char *state_names[] = {
  "UNUSED", "USED", "SLEEPING", "RUNNABLE", "RUNNING", "ZOMBIE"
};

static char *
state_str(int s)
{
  if (s < 0 || s >= (int)(sizeof(state_names) / sizeof(state_names[0])))
    return "?";
  return state_names[s];
}

// Tìm chỉ số của tiến trình có pid cho trước, -1 nếu không có.
static int
find_index(int pid)
{
  for (int i = 0; i < n; i++)
    if (list[i].pid == pid)
      return i;
  return -1;
}

// In một nút của cây với mức thụt lề tương ứng độ sâu.
static void
print_node(int idx, int depth)
{
  for (int i = 0; i < depth; i++)
    printf("    ");
  if (depth > 0)
    printf("|-- ");
  printf("%s (pid=%d, ppid=%d, state=%s, mem=%d)\n",
         list[idx].name,
         list[idx].pid,
         list[idx].ppid,
         state_str(list[idx].state),
         (int)(list[idx].memsize));
}

// DFS: in nút hiện tại rồi đệ quy vào các con (child.ppid == parent.pid).
static void
print_tree(int idx, int depth)
{
  if (visited[idx])
    return;               // chống vòng lặp
  visited[idx] = 1;
  print_node(idx, depth);

  for (int i = 0; i < n; i++) {
    if (!visited[i] && list[i].ppid == list[idx].pid)
      print_tree(i, depth + 1);
  }
}

int
main(int argc, char *argv[])
{
  memset(visited, 0, sizeof(visited));
  n = ptree(list, NPROC);
  if (n < 0) {
    fprintf(2, "pstree: ptree system call failed\n");
    exit(1);
  }

  // Gốc: không có cha (ppid == 0) hoặc cha không nằm trong danh sách.
  for (int i = 0; i < n; i++) {
    if (list[i].ppid == 0 || find_index(list[i].ppid) < 0)
      print_tree(i, 0);
  }

  // Phòng trường hợp còn nút chưa được thăm (dữ liệu bất thường).
  for (int i = 0; i < n; i++) {
    if (!visited[i])
      print_tree(i, 0);
  }

  exit(0);
}