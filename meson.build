project('toubic', 'c',
  version : '1.0.0',
  default_options : [
    'warning_level=2',
    'c_std=c11',
    'optimization=2',
    'debug=true'
  ],
  subproject_dir : 'extern'
)

# Import filesystem module
fs = import('fs')

# Dependencies
ncurses_dep = dependency('ncurses')
readline_dep = dependency('readline')

# Build subdirectories for dependencies
ahcon_proj = subproject('ahcon')
ahtui_proj = subproject('ahtui') 
mcc_proj = subproject('mcc', default_options : ['build_tests=' + get_option('build_tests').to_string()])

# Get the dependencies from subprojects
ahcon_dep = ahcon_proj.get_variable('ahcon_dep')
ahtui_dep = ahtui_proj.get_variable('ahtui_dep')
mcc_dep = mcc_proj.get_variable('mcc_dep')

# Include directories (handled by dependencies)

# Source files for main executable
toubic_sources = [
  'src/toubiC.c',
  'src/editor.c',
  'src/compiler.c', 
  'src/project.c'
]

# Main executable
toubic_exe = executable('toubiC',
  toubic_sources,
  include_directories : include_directories('include'),
  dependencies : [ncurses_dep, readline_dep, ahcon_dep, ahtui_dep, mcc_dep],
  install : true
)

# Tests
if get_option('build_tests')
  subdir('test')
endif

# Custom targets for compatibility with existing workflow
run_target('run',
  command : [toubic_exe]
)

run_target('run-demo', 
  command : [toubic_exe, '--mem', '1G', '--arch', 'x86']
)

