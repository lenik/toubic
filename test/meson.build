# ToubiC Test Suite
# Test executables for the main ToubiC project

# Test executables
test_sources = [
  'debug_main.c',
  'minimal_test.c',
  'simple_main.c', 
  'test_printf.c',
  'test_sample.c'
]

# Build test executables
foreach test_src : test_sources
  if fs.exists(test_src)
    test_name = fs.stem(test_src)
    executable(test_name,
      test_src,
      include_directories : include_directories('../include'),
      dependencies : [ncurses_dep, readline_dep, ahcon_dep, ahtui_dep, mcc_dep]
    )
  endif
endforeach

# Basic functionality tests
test('basic_test',
  toubic_exe,
  args : ['--help']
)

test('version_test',
  toubic_exe, 
  args : ['--version']
)
