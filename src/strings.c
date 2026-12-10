#include "header.h"

/* returns a pointer to a heap allocated string containing the content of the request */
char *str_content_alloc(struct memory_layout_node *node, char *line, size_t *starting_index, size_t *size)
{
	char *str = NULL;
	size_t j = *(starting_index);
	size_t str_size = 0;
	size_t backslash_count = 0;

	if (starting_index == NULL)
	{
		fprintf(stderr, "str_content_alloc() received a NULL pointer as the starting index\n");
		sfree(node);
		exit(EXIT_FAILURE);
	}

	while (line[j] != '\0')
	{
		if (line[j] == '"')
		{
			if ((backslash_count % 2) == 0)
				break;
		}

		if (line[j] == '\\')
			backslash_count++;
		else
			backslash_count = 0;

		j++;
	}

	if (line[j] != '"')
	{
		fprintf(stderr, "Unterminated string\n");
		exit(EXIT_FAILURE);
	}

	str_size = j - (*starting_index);
	str = smalloc(node, str_size + 1);

	memcpy(str, line + (*starting_index), str_size);
	str[str_size] = '\0';

	if (size != NULL)
		*(size) = str_size;

	*(starting_index) = j;	/* points to the closing quote */

	return str;
}

char *escape_backslashes(struct memory_layout_node *node, char *str)
{
	/* NOTE: add length via integer pointer parameter ? maybe */

	size_t raw_length = 0;
	uint64_t raw_i = 0;	/* iterator for the raw string (input with backslashes) */
	uint64_t ret_i = 0;	/* iterator for the returned string */

	uint64_t escape_characters = 0;

	char *ret_str = NULL;
	char temp = '\0';

	if (!str)
	{
		fprintf(stderr, "escape_backslashes(): str passed is NULL\n");
		sfree(node);
		exit(EXIT_FAILURE);
	}

	raw_length = strlen(str);

	for (;raw_i < raw_length; raw_i++)
	{
		printf("c: %c %lu %lu\n", str[raw_i], raw_i, ret_i);
		/* useless ? */
		if (str[raw_i] == '\0')
		{
			if (!ret_str)
				return str;
			else
				return ret_str;
		}

		if (escape_characters % 2 != 0)
		{
			Bool write = True;
			escape_characters++;
			if (str[raw_i] == '\\' ||
					(str[raw_i] == '\"') ||
					(str[raw_i] == '\''))
			{
				temp = str[raw_i];
			}
			else if (str[raw_i] == 'n' || str[raw_i] == 'r')
			{
				temp = '\n';
			}

			if (!ret_str)
			{
				ret_str = smalloc(node, raw_length + 1);
				memcpy(ret_str, str, ret_i);	/* copy string contents to buffer */
				printf("old: %s\nnew: %s\n", str, ret_str);
			}

			if (write) {
				ret_str[ret_i] = temp;
				ret_i++;
			} else {
				printf("Unknown escape sequence \'\\%c\'\n", str[raw_i]);
				ret_i++;
			}
		}
		else if (str[raw_i] == '\\')
		{
			escape_characters++;
		}
		else
		{
			if (ret_str)
				ret_str[ret_i] = str[raw_i];
			ret_i++;
		}
	}

	if (ret_str)
		ret_str[ret_i] = '\0';

	if (escape_characters % 2 != 0)
	{
		fprintf(stderr, "broken string ending with an escape character but no sequence\n");
		sfree(node);
		exit(EXIT_FAILURE);
	}

	if (!ret_str)
		return str;
	else
		return ret_str;
}
