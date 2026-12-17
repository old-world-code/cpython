/***********************************************************
Copyright 1991 by Stichting Mathematisch Centrum, Amsterdam, The
Netherlands.

                        All Rights Reserved

Permission to use, copy, modify, and distribute this software and its 
documentation for any purpose and without fee is hereby granted, 
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in 
supporting documentation, and that the names of Stichting Mathematisch
Centrum or CWI not be used in advertising or publicity pertaining to
distribution of the software without specific, written prior permission.

STICHTING MATHEMATISCH CENTRUM DISCLAIMS ALL WARRANTIES WITH REGARD TO
THIS SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY AND
FITNESS, IN NO EVENT SHALL STICHTING MATHEMATISCH CENTRUM BE LIABLE
FOR ANY SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT
OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

******************************************************************/

#include "allobjects.h"
#include "bltinmodule.h"
#include "import.h"
#include "compile.h"
#include <readline/readline.h>
#include <readline/history.h>
#undef NEWLINE	/* readline and token.h both define it */
#include <ctype.h>
#include <signal.h>

/* Resolve dotted names without executing anything typed at the prompt. */
static object *
lookup(char *name)
{
	char *part = strsep(&name, ".");
	object *v = dictlookup(getmoduledict(add_module("__main__")), part);
	if (!v)
		v = getbuiltin(part);
	XINCREF(v);
	while (v && name) {
		object *attr = getattr(v, strsep(&name, "."));
		DECREF(v);
		v = attr;
	}
	err_clear();
	return v;
}

static method dir;

static char *
complete(const char *text, int state)
{
	static object *names;
	static int i, builtins;
	if (!state) {
		int end = rl_point - (int)strlen(text) - 1, p = end;
		rl_completion_suppress_append = 1;
		builtins = end < 0 || rl_line_buffer[end] != '.';
		if (builtins)
			names = dir(NULL, add_module("__main__"));
		else {
			char *name;
			object *m;
			while (p && (isalnum((unsigned char)rl_line_buffer[p-1]) ||
					strchr("_.", rl_line_buffer[p-1])))
				p--;
			name = rl_copy_text(p, end);
			m = lookup(name);
			free(name);
			names = m && is_moduleobject(m) ? dir(NULL, m) : NULL;
			XDECREF(m);
		}
		i = 0;
	}
	while (names) {
		while (i < getlistsize(names)) {
			char *s = getstringvalue(getlistitem(names, i++));
			if (!strncmp(s, text, strlen(text)))
				return strdup(s);
		}
		DECREF(names);
		names = builtins ? dir(NULL, add_module("builtin")) : NULL;
		builtins = i = 0;
	}
	return NULL;
}

static int
tab(int count, int key)
{
	if (strspn(rl_line_buffer, " \t") >= (size_t)rl_point)
		return rl_insert(count, key);
	return rl_complete(count, key);
}

static void
inspect(object *v, int full)
{
	char *file, *name = NULL;
	int n = 0;
	FILE *out;
	void (*saved)(int);
	if (v && is_classmethodobject(v))
		v = classmethodgetfunc(v);
	if (v && is_funcobject(v)) {
		codeobject *co = (codeobject *)getfunccode(v);
		/* The first instruction is SET_LINENO. */
		unsigned char *code = (unsigned char *)GETSTRINGVALUE(co->co_code);
		n = code[1] + (code[2] << 8);
		file = getstringvalue(co->co_filename);
	}
	else if (v && is_methodobject(v))
		file = getmethodfile(v, &name);
	else {
		fprintf(stderr, "No source available.\n");
		return;
	}
	out = popen("awk -f '" SRCDIR "source.awk'", "w");
	if (!out) {
		perror("awk");
		return;
	}
	saved = signal(SIGPIPE, SIG_IGN);
	if (name)
		fprintf(out, "%d %s\n%s%s\n", full, name, SRCDIR, file);
	else
		fprintf(out, "%d %d\n%s\n", full, n, file);
	if (!strcmp(file, "<stdin>")) {
		HIST_ENTRY *h;
		while ((h = history_get(n++)) != NULL && !ferror(out))
			fprintf(out, "%s\n", h->line);
	}
	pclose(out);
	signal(SIGPIPE, saved);
}

static char *
read_command(char *prompt, int *lineno)
{
	char *line, name[256], q[3], extra;
	if (!dir) {
		dir = getmethod(getbuiltin("dir"));
		rl_bind_key('\t', tab);
		rl_completer_word_break_characters = " \t\n`'\"\\=+-*/%<>!&|^~:;,.()[]{}?";
		rl_completion_entry_function = complete;
		rl_variable_bind("show-all-if-ambiguous", "on");
	}
	line = readline(prompt);
	if (line && *line) {
		add_history(line);
		if (*lineno == 1 &&
		    (sscanf(line, " %255[a-zA-Z0-9_.] %2[?] %c", name, q, &extra) == 2 ||
		     sscanf(line, " %2[?] %255[a-zA-Z0-9_.] %c", q, name, &extra) == 2)) {
			object *v = lookup(name);
			inspect(v, q[1] == '?');
			XDECREF(v);
			*line = '\0';
		}
		/* SET_LINENO now indexes the source of definitions at the prompt. */
		*lineno = history_base + history_length - 1;
	}
	return line;
}

#define USE_READLINE
#include "tokenizer.c"
