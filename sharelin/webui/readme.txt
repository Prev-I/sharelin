Sharelin styles overview

Each style is a set of template(tpl) files placed in webui/style_name_folder. Some file names (like downloads.tpl, searches.tpl, etc.) are basic and sharelin opens them directly on request, however additional template files can be created and included (#include) within basic tpl files. Style is set in webui settings by folder name.

Here how are templates work: Sharelin opens template file and associates several arrays (or variables which are single-element arrays), when all data is set, template code is parsed and variables are substituted. Template can ommit variables, but it can't use undefined variables. 

The arrays (list of searches for instance) can't be indexed directly, however several arrays can be listed as a single set using #foreach-#endfor statement. In that case the block of text within #foreach-#endfor tags will be looped with index of all arrays incrementing simultaniously by 1. #foreach can't be inclusive (no #foreach in #foreach block).

There is also primitime if-else statement of the form:
#if $variable @operator value OR #if $variable
	block 1
#else
	block 2
#endif

#else block is optional
@operator can be either "=" or "!="
form #if $variable equals: #if $variable != 0 OR #if $variable != EMPTY_STRING

To include another template file, use "#include"

PATH SETTINGS: all file names except the ones in #include, MUST contain full path from webui root. For example: <img src="/webui/mystyle/img/pic.png">.

See default template for the examples.

The easiest way to make a new style is to copy default style and change tpl files.