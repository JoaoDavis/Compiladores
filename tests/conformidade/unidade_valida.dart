@Tag()
library sample.unit;
@library import 'primary.dart' if (dart.library.io == 'true') 'io.dart'
    deferred as prefix show Item hide Hidden;
export 'public.dart' show Public;
part 'fragment.dart';

typedef Shape = (Missing, {Other label});
extension type Id(Missing value) implements Unknown {
  Missing get item => value;
}
class Box<T extends Unknown> {
  final T value;
  const Box(this.value);
}
Future<Missing> run(Unknown input) async {
  Missing incompatible = 42;
  Map<Missing, List<Other>> nested = {};
  var shifted = incompatible >> count;
  var mapped = [
    if (input case (var x, label: var y) when x != null)
      'value ${x.method<Other>(y)}'
    else ...fallback,
  ];
  var selected = switch (input) {
    Id(item: var value) when value is Missing => value,
    _ => await prefix.load(mapped),
  };
  return selected;
}
