#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <assert.h>
#include <ctype.h>

#define DA_INIT 128
#define da_realloc realloc
#define da_assert assert

#define da_reserve(da, atleast) do {						\
  if ((da)->capacity == 0) {							\
    (da)->capacity = DA_INIT;							\
  }										\
  while ((da)->capacity < atleast) {						\
    (da)->capacity *= 2;							\
  }										\
  (da)->data = da_realloc((da)->data, (da)->capacity * sizeof(*((da)->data)));	\
} while (0)

#define da_append(da, value) do {	\
  da_reserve((da), (da)->count + 1);	\
  (da)->data[(da)->count] = value;	\
  (da)->count += 1;                     \
} while (0)

#define da_pop(da) ({							\
  da_assert((da)->count > 0 && "can't pop empty dynamic array");	\
  (da)->count -= 1;							\
  (da)->data[(da)->count];						\
})

#define da_append_buffer(da, buffer, size) do {		\
  da_reserve((da), (da)->count + (size));		\
  memcpy((da)->data + (da)->count, buffer, size);	\
  (da)->count += size;					\
} while (0)

#define da_append_cstring(da, str) do {	\
  size_t len = strlen(str);		\
  da_append_buffer((da), (str), len);	\
} while (0)

char *read_file(const char *path)
{
  char *buf = NULL;
  FILE *f = fopen(path, "rb");
  if (f == NULL)
    return NULL;

  fseek(f, 0, SEEK_END);
  size_t size = ftell(f);
  buf = malloc(size + 1);
  if (buf == NULL) {
    fclose(f);
    return NULL;
  }

  rewind(f);
  if (size != fread(buf, 1, size, f)) {
    fclose(f);
    free(buf);
    return NULL;
  }
  buf[size] = '\0';

  fclose(f);
  return buf;
}

int write_file(const char *path, char *text)
{
  FILE *f = fopen(path, "wb+");
  if (f == NULL)
    return -1;
  size_t size = strlen(text);
  if (size != fwrite(text, 1, size, f))
    return -1;
  fclose(f);
  return 0;
}

typedef struct {
  size_t capacity;
  size_t count;
  char **data;
} StringArray;

// WARNING: this function changes the original STR
char **str_split(char *str, char by, int *count)
{
  StringArray sa = { 0 };
  for (;;) {
    char *new_line = strchr(str, by);
    da_append(&sa, str);
    if (new_line != NULL) {
      new_line[0] = '\0';
      str = new_line + 1;
    } else {
      break;
    }
  }
  *count = sa.count;
  return sa.data;
}

typedef struct {
  size_t capacity;
  size_t count;
  char *data;
} String;

char *format_xml(const char *str)
{
  int indent = 0;
  String xml = { 0 };
  const char *p = str;
  int add_indent;
  while (*p != '\0') {
    add_indent = 0;
    const char *start = p;
    if (p[0] == '<') {
      if (p[1] != '/')
	add_indent = 1;
      else
	indent -= 1;
      while (*p != '\0' && *p != '>')
	p += 1;
      p += 1;
    } else {
      while (*p != '\0' && *p != '<')
	p += 1;
    }
    for (int i = 0; i < indent; i++)
      da_append(&xml, '\t');
    da_append_buffer(&xml, start, p - start);
    da_append(&xml, '\n');
    if (add_indent) indent += 1;
  }
  da_append(&xml, '\0');
  return xml.data;
}

int main()
{
  const char *f1 = "./test/OldXml";
  const char *f2 = "./test/NewXml";
  char *f1_content = read_file(f1);
  char *f2_content = read_file(f2);

  int line_count = 0;
  char **lines1 = str_split(f1_content, '\n', &line_count);
  char **lines2 = str_split(f2_content, '\n', &line_count);
  for (int i = 0; i < line_count; i++) {
    char xml1_name[] = "temp_xml1";
    char xml2_name[] = "temp_xml2";
    write_file(xml1_name, format_xml(lines1[i]));
    write_file(xml2_name, format_xml(lines2[i]));
    system("diff -u1 temp_xml1 temp_xml2");
  }
}
