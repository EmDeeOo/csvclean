project('csvclean', 'c',
  version: '0.1.0',
  license: 'MIT',
  meson_version: '>= 1.1.0',
  default_options: [
    'c_std=c17',
    'warning_level=3',
    'buildtype=debugoptimized',
  ],
)

cc = meson.get_compiler('c')
add_project_arguments(cc.get_supported_arguments(
  '-Wshadow',
  '-Wstrict-prototypes',
  '-Wmissing-prototypes',
  '-Wformat=2',
  '-Wvla',
  '-Wcast-qual',
  '-Wpointer-arith',
  '-Wundef',
), language: 'c')

inc = include_directories('include')

# The library: static and shared, only csvc_ symbols exported.
libcsvclean = both_libraries('csvclean',
  'src/lib/csvclean.c',
  'src/lib/tokenizer.c',
  include_directories: inc,
  c_args: ['-DCSVCLEAN_VERSION="@0@"'.format(meson.project_version())],
  gnu_symbol_visibility: 'hidden',
  version: meson.project_version(),
  soversion: '0',
  install: true,
)
install_headers('include/csvclean.h')

pkg = import('pkgconfig')
pkg.generate(libcsvclean.get_shared_lib(),
  name: 'csvclean',
  filebase: 'csvclean',
  description: 'Streaming CSV checker and repairer',
)

# In-tree users link the static library, which also gives tests access to
# internal symbols later on.
csvclean_dep = declare_dependency(
  include_directories: inc,
  link_with: libcsvclean.get_static_lib(),
)

csvclean_exe = executable('csvclean',
  'src/cli/main.c',
  'src/cli/msg.c',
  dependencies: csvclean_dep,
  install: true,
)

subdir('tests')
