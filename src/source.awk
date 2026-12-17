# The REPL supplies a Python line number or C method name, then a filename.
# For definitions at the prompt the source follows on the same pipe.
function read_line() {
	return (file == "<stdin>" ? getline : (getline < file)) > 0
}

function python(first,    indent, continued) {
	if (file != "<stdin>")
		while (--first > 0) if (!read_line()) return
	if (!read_line() || !/^[ \t]*def[ \t]/) return
	indent = match($0, /[^ \t]/)
	do {
		source = source $0 "\n"
		if (!full && sub(/:.*/, ":", source)) return
		continued = /\\$/
	} while (read_line() && (continued || !NF || match($0, /[^ \t]/) > indent))
}

# Index K&R definitions by C symbol, then follow the exported method name.
function c_method(name,    type, args, body, defs, macro, more) {
	while (read_line()) {
		if (/^(static )?object [*]$/) {
			type = $0
			if (!read_line()) return
			split($0, args, /[(]/)
			body = type "\n" $0
			while (read_line() && (full || !/^[{]/)) {
				body = body "\n" $0
				if (/^[}]/) break
			}
			defs[args[1]] = body
		}
		# mathmodule.c generates its wrappers with FUNC1 and FUNC2.
		if (/^#define FUNC[12][(]/) {
			split($2, args, /[(]/)
			do {
				if (!read_line()) return
				more = sub(/ *\\$/, "")
				macro[args[1]] = macro[args[1]] substr($0, 2) "\n"
			} while (more)
		}
		if (/^FUNC[12][(]/) {
			split($0, args, /[(, )]+/)
			body = macro[args[1]]
			gsub(/stubname/, args[2], body)
			gsub(/func/, args[3], body)
			if (!full) sub(/ *[{].*/, "", body)
			defs[args[2]] = body
		}
		if ($0 ~ "^[ \t]*[{]?[ \t]*\"" name "\",") {
			split($0, args, /,[ \t]*|[}]/)
			source = defs[args[2]]
			return
		}
	}
}

BEGIN {
	getline
	full = $1
	target = $2
	getline file
	if (target ~ /^[0-9]+$/) python(target)
	else c_method(target)
	if (!source) { print "No source available."; exit }
	sub(/\n+$/, "", source)
	if (full) print source | (ENVIRON["PAGER"] ? ENVIRON["PAGER"] : "more")
	else print source
}
