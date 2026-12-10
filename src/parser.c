#include "header.h"

const Bool verbose = True;

void json_parse(struct memory_layout_node *node, const char *file_path, uint32_t num_entries, json_data json_entry[])
{
	/* json_state is an enum defined in src/enums.h
	 * it is used in order to store the current parsing mode (or the type of value expected */
	json_state state = EXPECT_KEY;

	char *line = NULL;	/* used for storing the line buffer in the file */

	size_t total_allocations = 0;

	/* needs to be ABOVE zero at all times */
	size_t buffer_increment = STARTING_ALLOCATION;

	size_t start_quote_index = 0;

	size_t i = 0;	/* used for the current char */
	size_t str_size = 0;
	char *key_value = NULL;	/* TODO fix the thousands of memory leaks/lost pointers */
	char *content = NULL;	/* TODO fix the thousands of memory leaks/lost pointers */

	char buf[LINE_LEN];
	/* double value = 0;*/
	size_t index;
	char *p;
	void *tmp;		/* for reallocs */
	size_t len;		/* for len operations */
	uint32_t num_lookups = 0;	/* (iterator) counts the number of entries looked up exits when
					   everything is done */

	/* relative to the current entry (the key value being looked up
	 * example: in the following line: { "name": "John" } the key 
	 * value being looked up is name and the content associated with
	 * the key value is "John" */
	uint32_t current_entry = 0;	/* store the current entry being looked up */
	Bool key_failure = False;	/* only true when a key isn't matched example: 
					   if we're looking for "name" and we found it,
					   key_failure is set to false */
	Bool fail = True;	/* used for error checking in Bool parsing */
	FILE *fp = NULL;


	/* END of declaration section (C89) */


	/* prevent useless file parsing */
	if (file_path == NULL || (num_entries > 0 && json_entry == NULL))
	{
		fprintf(stderr, "Invalid arguments to json_parse()\n");
		exit(EXIT_FAILURE);
	}

	/* open file and then check if it exists */
	fp = fopen(file_path, "r");
	file_check(fp, file_path);


	/* This section turns a multi-line file into one line.
	 */
	total_allocations += STARTING_ALLOCATION;
	line = smalloc(node, total_allocations);
	line[0] = '\0';

	while (fgets(buf, sizeof(buf), fp))
	{
		p = strchr(buf, '\n');

		if (p)
			*p = '\0';

		index = strlen(buf);

		len = strlen(line);
		/* Reallocation */
		/* possible interege ovverflowd */
		if (len + index + 2 > INT64_MAX || len + index + 2 > total_allocations)
		{
			buffer_increment = STARTING_ALLOCATION;
			do 
			{
				/* increment the buffer size exponentially */
				total_allocations += buffer_increment;
				buffer_increment <<= 1;
			} while (len + index + 2 > total_allocations);

			tmp = srealloc(node, line, total_allocations);
			line = tmp;
		}
		/* Reallocation */

		memcpy(line + len, buf, index);
		line[len + index] = ' ';
		line[len + index + 1] = '\0';
	}
	fclose(fp);

	/* This section turns a multi-line file into one line. */

	printf("CODE: %s\n", line);

	i = 0;
	key_value = NULL;

	while (line[i] != '\0' && num_lookups < num_entries)
	{
		if (isspace((unsigned char)line[i]))
		{	/* isspace checks every whitespace */
			i++;
			continue;
		}

		switch (line[i])
		{
		/* Arrays: ["California", 1, true, null, { Object }] */
		/* This Array parser is only parsing string, number values. */
		case '[':
			i = json_array_parser(node, json_entry[current_entry].content, line, i);
			state = EXPECT_KEY;
			num_lookups++;
			break; 
		case ']':
			/* end of the array */
			break;
		case '}':
			/* end of object definition */
			break;
		case '{':
			/* start of object definition */
			break;
		case ',':
			/* comma for seperating */
			break;
		case ';':
			break;
		case '=':	/* both characters are accepted */
		case ':':
			if (state == EXPECT_COLON)
			{
				state = EXPECT_CONTENT;
			}
			else if (state == EXPECT_KEY)
			{
				fprintf(stderr, "Syntax error in JSON, a colon is only expected to be after a key_value\n");
				/* TODO print context for easy debugging */

				exit(EXIT_FAILURE);
			}
			else
			{
				fprintf(stderr, "Syntax error in JSON, expected content (value).\nDouble colons are not allowed */ \n");

				if (key_value != NULL)
					print_context(line + i - strlen(key_value) - 3 , ':', 20, "Remove colon here");
				else
					print_context(line + i, ':', 20, "Remove colon here");
				exit(EXIT_FAILURE);
			}

			break;
		case '"':
			if (state == EXPECT_KEY)
			{
				start_quote_index = i + 1;

				key_value = str_content_alloc(node, line, &start_quote_index, &str_size);
				if (verbose)
				{
					printf("key value -> %s\n", key_value);	/* prints the key_value as a test */
				}

				key_failure = False;
				current_entry = key_match(&key_failure, key_value, num_entries, json_entry);

				if ((!key_failure) && current_entry >= num_entries)
				{
					fprintf(stderr, "key_match() returned an invalid index\n");
					sfree(node);
					exit(EXIT_FAILURE);
				}

				if (!key_failure)
				{
					json_entry[current_entry].key_value = key_value;
					printf("entry : %d has been found under the name \"%s\"\n", current_entry, key_value);
					state = EXPECT_COLON;
				}
				else
				{
					fprintf(stderr, "Key not found: \"%s\"\n", key_value);
					sfree(node);
					exit(EXIT_FAILURE);
				}

				if (str_size > INT32MAX)
				{
					fprintf(stderr, "Avoided integer overflow in json_parse()\n");
					fprintf(stderr, "%lu is greater than the upper bound: %d\n", (unsigned long)str_size, INT32MAX);
					sfree(node);
					break;
				}

				i += (to_uint32(str_size) + 1);
				start_quote_index = 0;
				break;
			}
			__attribute__ ((fallthrough));
		default:
			/* full expression is only true if the start_quote_index is 0 */
			if ((!start_quote_index) && state == EXPECT_CONTENT)
			{
				if (json_entry[current_entry].type.data_type == STRING && json_entry[current_entry].type.content_type == VALUE)
				{
					if (line[i] == '"')
					{
						start_quote_index = i + 1;
					}

					/* get the value in the line & store it inside of content string */
					content = str_content_alloc(node, line, &start_quote_index, &str_size);
					tmp = content;
					content = escape_backslashes(node, content);
					if (content != tmp)
					{
						printf("tmp: %s\n", (char*)tmp);
						free(tmp);
					}

					json_entry[current_entry].content->type = VALUE;
					json_entry[current_entry].content->value.data.string = content;

					i += (to_uint32(str_size) + 1);
					state = EXPECT_KEY;
					num_lookups++;
				}
				else if (json_entry[current_entry].type.data_type == INTEGER && json_entry[current_entry].type.content_type == VALUE)
				{
					/* TODO store the information (buffer was allocated) somewhere in
					 * order to prevent memory leaks */

					json_entry[current_entry].content->type = VALUE;
					/* json_entry[current_entry].content = malloc(sizeof(int64_t)); */
					i += parse_integer(line + i, &json_entry[current_entry].content->value.data.integer);
					if (verbose)
					{
						printf("integer value -> %" PRIu64 "\n", json_entry[current_entry].content->value.data.integer);
					}

					state = EXPECT_KEY;
					num_lookups++;
				}
				else if (json_entry[current_entry].type.data_type == FLOAT && json_entry[current_entry].type.content_type == VALUE)
				{
					json_entry[current_entry].content->type = VALUE;
					floating_point_parsing(line, &i, &json_entry[current_entry].content->value.data.ffloat);
					state = EXPECT_KEY;
					num_lookups++;
				}
				else if (json_entry[current_entry].type.data_type == BOOL &&
						json_entry[current_entry].type.content_type == VALUE)
				{				
					json_entry[current_entry].content->type = VALUE;
					json_entry[current_entry].content->value.data.boolean =
					parse_bool(&fail, line + i);
				
					if (fail)
					{
						fprintf(stderr, "Invalid boolean: %.10s\n", line + i);
						sfree(node);
						exit(EXIT_FAILURE);
					}
				
					/* increment index depending on the value
					 * increment by 3 if it's "true" and 4 if it's isn't */
					i += str_n_compare(line + i, "true", 4) == 0 ? 3 : 4;
				
					state = EXPECT_KEY;
					num_lookups++;
				}
			}
		}
		i++;
	}

}
