# Api tests
#
test_api = executable('test_api',
  'test_api.c',
  dependencies: csvclean_dep
)

test('api', test_api)

test('exports', find_program('check_exports.sh'), args: [libcsvclean.get_shared_lib()] )
test('cli --help', csvclean_exe, args: ['--help'] )
test('cli --version', csvclean_exe, args: ['--version'] )

test('cli unknown option', csvclean_exe, args: ['--bogus'], should_fail: true)
test('cli missing argument', csvclean_exe, args: ['-o'], should_fail: true)
test('cli bad --color', csvclean_exe, args: ['--color=sometimes'], should_fail: true)
test('cli bad delimiter', csvclean_exe, args: ['-d', ',,'], should_fail: true)

# Tokenizer tests
#
test_tok = executable('test_tok',
  'test_tok.c',
  include_directories: include_directories('../src/lib'),
  dependencies: csvclean_dep
)
test('tokenizer',test_tok)
