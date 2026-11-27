import subprocess
import sys

base = ['a', 'a.b', 'a?.b', 'a[0]', 'a?[0]', 'a()', 'a<T>',
        '(a)', '(a,)', '[a]', '{a:b}', 'this', 'super', '1',
        'a!', 'a++', 'await', 'throw a', 'a..b', 'a?..b', '<T>[]',
        'C.new', 'C<T>.new', '() => a']
suffixes = ['', '.x', '?.x', '[0]', '?[0]', '()', '<T>', '!', '++', '--',
            ' = b', ' += b', ' + b', ' ?? b', ' ? b : c', '..x', '?..x']
expressions = [x + y for x in base for y in suffixes]
expressions += ['a ' + op + ' b ' + op2 + ' c' for op in ['+', '*', '<', '==', '&&', '||', '??']
                for op2 in ['+', '*', '<', '==', '&&', '||', '??']]
expressions += [prefix + atom + suffix for prefix in ['!', '~', '-', '++', '--', 'await ', 'throw ']
                for atom in ['a', 'a.x', 'a[0]', 'a()', '(a)', '(a,)', '[a]', 'super', '1', 'C.new']
                for suffix in ['', ' + b', '.x', '++']]
expressions += [x + op + y for x in ['a', 'a.x', 'a()', '1', '(a)', '[a]', 'C.new', 'super']
                for op in [' = ', ' += ', ' ??= ']
                for y in ['b', 'throw b', 'b..x', 'b = c']]
symbols = ['~', '*', '/', '%', '~/', '+', '-', '<<', '>>', '>>>', '>', '>=',
           '<', '<=', '==', '&', '^', '|', '[]', '[]=', 'void', 'foo.bar',
           '=', '!=', '&&', '!', ']', '[', '+=', 'foo.new.x']
expressions += ['#' + symbol for symbol in symbols]
elements = ['a', '?a', 'a:b', '?a:b', 'a:?b', '?a:?b', '...a', '...?a',
            'if (a) b', 'if (a) b else c', 'for (var x in xs) x',
            'await for (var x in xs) x', '', 'a,', ',a', 'a,,b', '...']
expressions += [left + elem + right for left, right in [('[', ']'), ('{', '}'),
                                                        ('<int>[', ']'), ('const [', ']')]
                for elem in elements]
record_fields = ['', 'a', 'a,', 'a,b', 'a,b,', 'name:a', 'name:a,', 'a,name:b',
                 ':a', 'a,,b', ',', 'name:', 'a:b:c']
expressions += [prefix + '(' + fields + ')' for prefix in ['', 'const '] for fields in record_fields]
expressions += [prefix + '(' + parameter + ')' + body for prefix in ['', '<T>']
                for parameter in ['', 'int x', 'x', 'int x,', '{required int x}']
                for body in [' => x', ' async => x', ' { return x; }', ' async { return x; }',
                             ' sync* { yield x; }', ' sync => x', ' async* => x']]
expressions += ['obj' + first + second for first in ['..x', '?..x', '..[0]', '?..[0]', '..f()']
                for second in ['', '..y', '?..y', '.y', '[0]', '()', ' = a', ' += a', '++']]
patterns = ['a', '_', '1', '-1', 'null', 'true', "'x'", '#foo', 'A.b',
            'const (1 + 2)', 'const C()', 'var a', 'final a', 'int a',
            '>= a | b', '== 1', '[a,b]', '<int>[a,...b]', "{'x': a}",
            '(a,b)', '(:a)', 'Point(x:a)', 'p.Point<int>(:a)']
expressions += ['[' + pattern + suffix + '] = value' for pattern in patterns
                for suffix in ['', '?', '!', ' as T', ' && b', ' || b', ' as T as U']]
guards = ['a', 'int x', '[var x]', '>= 1', '_']
guard_suffixes = ['', ' when true', ' when x > 0', ' when ', ' when a && b']
expressions += ['[if (value case ' + pattern + guard + ') x]' for pattern in guards for guard in guard_suffixes]
expressions += ['switch (value) { ' + pattern + guard + ' => x, _ => y }'
                for pattern in guards for guard in guard_suffixes]
expressions += ['switch (v) { _ when ' + guard + ' => result }' for guard in
                ['(a)', '(a) => (b)', 'f((a) => a)', 'a + (b)', '(a) && (b)',
                 'switch (v) { _ => true }', '[1, 2].isEmpty', "(a) => '${x}'", '']]
expressions += [word + suffix for word in ['await', 'yield', 'get', 'set', 'when', 'async', 'sync']
                for suffix in ['', '()', '(a)', '[0]', '?.x', '..x', '++', '--', ' + a', ' - a',
                               ' * a', ' !a', ' = a', '(a).x = b', '[0]++']]
expressions += [left + op + right for left in ['a', 'a.x', 'a[i]', 'a()', '(a)', '[a]', 'C.new']
                for op in [' = ', ' ??= ', ' += ', ' *= ', ' ~/= ', ' >>>= ']
                for right in ['b', 'c = d', 'throw e', 'obj..x']]
expressions += ["''", '""', "'hello'", '"hello"', "'''hello'''", '"""hello"""',
                "r'hello $name'", 'r"hello ${name}"', "'a' 'b'", "'a' '${x}' 'b'",
                "'$a ${f({'x':1})} $b'", "'\\$name'", "'\\\\$name'",
                "'${f((a) => a)}'", "'${switch(x){_ => 1}}'", "'${}'",
                "'${x'", "'abc", "'\\xZZ'"]
expressions += ['0', '42', '1_000', '12__34', '1_', '0x1', '0xFF_01', '0x_1',
                '0x', '.5', '1.5', '1.', '1.e2', '1e2', '1e-2', '1e+',
                '1_2.3_4e5_6', '0b101', '0123', '-0x10']
guard_expressions = ['a', '(a)', 'a && b', 'a || b && c', 'a ? b : c',
                     'a = b', 'f(a)', 'f((x) => x)', '(x) => x', '(x) => (y)',
                     'switch (v) { _ => true }', "'${x}'", 'await f()',
                     'throw e', 'a..x', '']
case_patterns = ['_', 'a', 'int x', '[var x]', 'Point(x: var x)', '>= 0', 'a || b']
expressions += ['switch (v) { ' + pattern + ' when ' + guard + ' => result }'
                for pattern in case_patterns for guard in guard_expressions]
type_arguments = ['T', 'List<T>', 'Map<String, List<int>>', 'void Function(int)', '(int, String)',
                  'void Function<T extends num>(T)', 'int Function({required String name})',
                  'int Function(int, [String])', '(int x, {String name})',
                  'Map<String, (int, {String name})>', 'void Function(void Function(int))',
                  'List<Map<String, List<int?>>>', 'int Function<T extends num>(T, {T value})',
                  'T?', 'List<T?>', 'T extends num', '', 'T,']
expressions += ['f<' + typ + '>' + suffix for typ in type_arguments
                for suffix in ['', '(a)', '[0]', '?[0]', '?.x', '!', '..x', '?..x',
                               ' + 1', ' == x', ' = x']]
constructor_names = ['C', 'p.C', 'C.named', 'p.C.named', 'C<T>', 'p.C<T>',
                     'C<T>.named', 'p.C<T>.named', 'C<T>.new', 'C<>', 'C<T,>']
constructor_args = ['()', '(a)', '(a, b)', '(name: a)', '(a, name: b)', '(,)', '(name:)', '']
expressions += [prefix + name + args for prefix in ['new ', 'const ']
                for name in constructor_names for args in constructor_args]
arguments = ['', 'a', 'a,b', 'a,', 'name:a', 'a,name:b', 'a,,b', ',a', 'name:',
             'name:a,', 'a:b,c:d', '...a', 'if (x) y']
expressions += [callee + '(' + args + ')' for callee in ['f', 'obj.f', 'f<T>', 'super']
                for args in arguments]
branches = ['a', 'b = c', 'throw e', 'obj..x', '(obj..x)', '(x) => x',
            '() { return a; }', '[a] = b', '([a] = b)', 'switch (v) { _ => x }', '']
expressions += ['flag ? ' + yes + ' : ' + no for yes in branches for no in branches]
expressions += ['obj' + selector + op + right for selector in ['..x', '?..x', '..[i]', '..f().x']
                for op in [' = ', ' += ', ' ??= ']
                for right in ['a', 'a = b', 'throw e', 'obj..y', '(obj..y)', 'f(obj..y)', '']]
outer_patterns = ['(a)', '(a,b)', '(:a)', '[a,...b]', '<int>[a,b]', "{'a':a}",
                  "{'a':a,...}", 'P(a)', 'P<int>(x:a)', 'P(:a)', '[a || b]',
                  '[a && b || c]', '[const (1 + 2)]', '[-1]', '[A.b]', '[a + b]']
expressions += [pattern + op + right for pattern in outer_patterns
                for op in [' = ', ' += ', ' ??= ']
                for right in ['value', 'a = b', 'throw e', 'obj..x', '']]
member_names = ['foo', 'new', 'this', 'super', 'await', 'yield', 'get', 'set',
                'when', 'async', 'sync', 'class', 'void']
expressions += [base + selector + member + suffix
                for base in ['obj', 'C<T>', 'obj()', 'super']
                for selector in ['.', '?.', '..', '?..']
                for member in member_names for suffix in ['', '()', ' = value']]
type_tests = ['is T', 'is! T', 'as T', 'is void Function(int)', 'as List<int>', 'is void',
              'is T?', 'as T?', 'is void Function(int)?', 'is List<T?>']
binary_ops = ['*', '/', '~/', '%', '+', '-', '<<', '>>', '>>>', '&', '^', '|',
              '<', '>', '<=', '>=', '==', '!=', '&&', '||', '??']
expressions += ['a ' + test + ' ' + op + ' b' for test in type_tests for op in binary_ops]
expressions += ['a ' + op + ' b ' + test for op in binary_ops for test in type_tests]
expressions += ['a ' + test + suffix for test in type_tests
                for suffix in ['.x', '?.x', '[0]', '?[0]', '()', '!', '++', '..x', '?..x', ' ? b : c']]
expressions += ['a is ' + typ + ' ' + suffix for typ in ['T?', 'List<T?>?', 'void Function(int)?']
                for suffix in ['..x', '?..x', '? b : c', '&& b', '== b', ';', '']]
expressions += ['flag ? a is ' + typ + ' : b' for typ in ['T?', 'List<T?>?', 'void Function(int)?']]
expressions += ['switch (v) { _ when a is ' + typ + ' => b }'
                for typ in ['T?', 'List<T?>?', 'void Function(int)?']]
expressions += ['a is T? ?? b', 'a is T?? b', 'a is T??? b', 'a as T? ?? b',
                'a is T? ? b : c', 'a is T??b:c', 'f<T>=b', 'f<List<T>>=b']
expressions += ['a is ' + typ for typ in ['T? Function()', 'T? Function(int)?',
                                             'List<T?>? Function(String)', 'T? Function() Function()']]
targets = ['a', 'a.b', 'a?.b', 'a[i]', 'a?[i]', 'f().x', '(a).x', 'super.x',
           'a!', 'a!.x', 'f<T>', 'C.new', '(a)', '1', '[a]', 'f()']
expressions += [prefix + target + suffix for target in targets
                for prefix, suffix in [('', '++'), ('', '--'), ('++', ''), ('--', ''),
                                       ('', ' = b'), ('', ' += b'), ('', ' ??= b')]]
list_branches = ['[i]', '[i,j]', '[...i]', '[i ? j : k]', '<T>[]']
branch_suffixes = ['', ' + x?[0]', ' is T?', ' ? [x] : y', ' ?? x?[0]']
expressions += [form.format(branch + suffix) for branch in list_branches
                for suffix in branch_suffixes
                for form in ['a ? {} : z', 'a ? b : c ? {} : z',
                             'a ? b ? {} : z : v', '{{a?{} : z}}']]
expressions += [left + ' ? [a] : b'
                for left in ['a++', '++a', 'a is T', 'a as T', 'a is T?',
                             '-super', '~super', 'f<T>', 'A.B.C', 'A?.B']]
expressions += ['flag ? a?[i] : b ? [c, d] : e', 'a is T?<T>', 'a is T ? <T>[] : b',
                '-super && b', '~super ?? b', '-super ..x', '~super ?..x']
expressions += ['a ? ' + branch + ' : z'
                for branch in ['[i] + f<T,U>', '[i] is T? && b', '[i] is T? ?? b',
                               '[i] is T? == b', '[] + a?[0]', '[?a] + b?[0]',
                               '[a:b] + c?[0]', 'b ? [i] : c?[j]',
                               'switch (v) { _ => b ? [i] : c }',
                               '() { var y = b ? [i] : c; }']]
expressions += ['{a?[b]: ?c}', '{?a?[b]: ?c}', '[a?[b]: ?c]',
                'flag ? {a?[b]: ?c} : d']
expressions += ['obj..' + receiver + tail
                for receiver in ['x', 'x.y', '[i]', 'f()', 'x<T>', 'x!', 'x?.y', 'x?[i]']
                for tail in ['.new', '.new()', '!.x', '.x', ' = v', ' += v',
                             '..y', '?[i]', '!', '<T>', '()', '++']]
expressions += [prefix + designation + '()' for prefix in ['new ', 'const ']
                for designation in ['p.C.new', 'A.B.C.D', 'C?', '(int, int)',
                                    'int Function()', 'void', 'dynamic',
                                    'A<T>.B', 'A<T>.B.C', 'A.B<T>.C', 'A.B.C<T>']]
gt_ops = ['> =', '> >', '> /* separador */ >', '> >>', '>> >', '> > >',
          '> > =', '> >=', '>> =', '> >>=', '> >> =', '>> >=', '>>> =']
expressions += [left + ' ' + op + right for op in gt_ops
                for left in ['a', 'super', '-super', 'f<T>', 'obj..value']
                for right in [' b', ' b + c', ' b < c', '']]
expressions += ['super<T> > a', 'super<T>() > a', 'super<T>', 'a > = b < c']
expressions += [prefix + 'super<T>' + suffix
                for prefix in ['-', '~', '- -']
                for suffix in ['', '()', '[0]', ' > a', ' + a', '.new', '!']]
expressions += ['(-super)<T>', '(~super)<T>[0]', '-super.x<T>']
expressions += ['f<T>> b', 'f<T>>> b', 'f<T>>>> b', 'f<List<T>>>> b',
                'a is /* tipo */ ! T > = b', 'a is ! T > b', 'a is T? ?',
                'a is p.q.T', 'f<void? Function()>()', 'f<p.get>()',
                'f<Function<T>(T), await, yield>()',
                '#> =', '#> >', '#> >>', '#> > >',
                'switch (v) { > = 0 => a }', '[if (v case > = 0) a]',
                '[> = 0] = v', '[> > 0] = v']
expressions += [name + suffix
                for name in ['get', 'Function', 'get.C', 'p.get', 'p.C', 'p.when',
                             'await.C', 'dynamic', 'type', '(C)', 'p?.C',
                             'augment', 'p.augment', 'augment.C']
                for suffix in ['.new', '.new()', '<T>.new', '<T>.new()',
                               '<T>.new.x', '.new = a', '.new++']]
expressions += ['throw ' + operand + suffix
                for operand in ['a++', '(a++)', 'a--', '(a--)', 'a']
                for suffix in ['[0]', '.x', '!', '()', '<T>', '..x', ' + b', '']]
expressions += ['new augment()', 'new augment.C()', 'new p.augment()',
                'p.augment()', 'augment.foo()']
expressions += [form.format(operand + suffix)
                for form in ['() => {}', 'a = {}', 'a ? b : {}', 'f({}, 2)']
                for operand in ['a++', '(a++)']
                for suffix in ['[0]', '.x', '!', '()', ' < b']]
for_prefixes = ['item', 'await', 'yield', 'obj.item', '(a,b)', 'int item', 'var (a,b)',
                'var p.Ponto<int>(:x)', 'final <int>[a]', 'int? x', 'p.T x',
                '(int, int) x', 'int Function() x', '@A final int? x', 'late final x',
                'late var x', 'covariant var x', 'late const x', 'var final x',
                'var (x)?', 'var (x) as T', 'var P(x) || y', 'var item = outro', 'var a, b',
                "var {'${foo}':x}", "@A('${f()}') var x", 'final (int,int) await',
                'final (int,int) get', 'final (int,int) Function() x',
                'var Function(:x)', 'final Function(:x)', 'final Function() x',
                'final Function<T>(T) x']
expressions += [form.format(prefix) for prefix in for_prefixes
                for form in ['[for ({} in itens) x]', '{{for ({} in itens) x}}',
                              '[if (ok) for ({} in itens) x else y]']]
expressions += [form.format(pattern)
                for pattern in ['{...}', '{...var x}', '[...var x]', '(...x,)']
                for form in ['[if (v case {}) x]', 'switch (v) {{ {} => x }}',
                              '[{}] = v']]
expressions += ['switch (v) { {' + key + ': x} => x }'
                for key in ['a = b', 'a += b', 'a..b', 'throw a', '(x) => x',
                            'a ? [b] : c', 'a?[b]', '[a] = b', '(a:b)']]
expressions += ['flag ? [for (var x in obj..items) x] : []',
                'Obj()..x = [for (var x in obj..items) x]',
                'flag ? [for (a..b; true; a..b) x] : []',
                'flag ? [for (var a = obj..items; true;) a] : []',
                'flag ? switch (v) { {x..y: p} => p } : z']
expressions += ['[for (' + init + '; ok; next()) x]'
                for init in ['@A p.T x = item', 'p.T? x = item', '(int,int) x = item',
                             'final (int,int) x = item', 'var p.Ponto<int>(:x) = ponto',
                             'final <int>[x] = itens', 'late final x = item',
                             'covariant var x = item', 'obj.get()', 'late = item',
                             'a, b', 'a +']]
typed_patterns = ['x as void', 'x as void Function()?', 'x as dynamic',
                  'x as T as U', 'x?', '(x,y)', 'C.x', 'T? x', 'p.T? x',
                  '(int,int) x', 'T as', 'var x', 'final int x',
                  'void(:x)', 'var C(x)', 'final 1', '[var [x]]', '[x: y]', '[:x]']
expressions += ['switch (v) { ' + pattern + guard + ' => x }'
                for pattern in typed_patterns
                for guard in ['', ' when ok', ' when y is T?', ' when']]
expressions += ['switch (v) { T when when ok => v }']
expressions += ['switch (v) { x when when ' + tail + ' => x }'
                for tail in ['', '< y', '!', '++', 'as T']]
expressions += ['switch (v) { ' + name + ' => x }'
                for name in ['get.foo', 'p.get.x', 'p.get.new', 'Function.foo',
                             'p.get', 'p.T.new']]
formal_signatures = ['(p.T x)', '((T,T) x)', '(T? x)', '(@A p.T x)',
                     '(required a)', '({x: 1})', '([x: 1])', '([x = 1], y)',
                     '(var T x)', '(a, [b], {c})', '(a<T>)', '(int a<T>)',
                     '(late)', '(late x)', '(late T x)', '({required})',
                     '(covariant this.x)', '(var this.x())', '(final super.x)',
                     '(Function() x)', '(T Function())',
                     '({required (T,U) x})', '([covariant (T,U) x])',
                     '(late (T,U) x)', '(T Function(@A int) x)',
                     '(int callback<T>(T a)?)',
                     '<@A T>()', '<@A(1 > 0) T>()', '<@A.x<T>() T>()',
                     '<T?>()', '<p.T>()', '<void>()', '<List<T>>()',
                     '<T extends void>()']
expressions += [params + body for params in formal_signatures
                for body in [' => x', ' async => x', ' { return x; }']]
expressions += ['f<Function(@A int)>()', 'switch (v) { var x when => x }']
data = '\n'.join(expressions) + '\n'
reference = subprocess.run(['java', '-cp', 'build/antlr-dart;build/antlr-4.9.3-complete.jar', 'ProbeLote'],
                           input=data, capture_output=True, text=True, encoding='utf-8', errors='replace', check=True)
local = subprocess.run(['build/probe_lote.exe'], input=data, capture_output=True,
                       text=True, encoding='utf-8', errors='replace', check=True)
ref, got = reference.stdout.splitlines(), local.stdout.splitlines()
if len(ref) != len(expressions) or len(got) != len(expressions):
    raise RuntimeError((len(ref), len(got), len(expressions), reference.stderr, local.stderr))
mismatches = [(s, a, b) for s, a, b in zip(expressions, ref, got) if a != b]
for s, a, b in mismatches:
    print(('REJEITADA' if a == '1' else 'ACEITA'), s)
print('comparados:', len(expressions), 'divergencias:', len(mismatches))
sys.exit(bool(mismatches))
