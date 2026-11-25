import java.io.*;
import org.antlr.v4.runtime.*;
public class ProbeLote {
    public static void main(String[] args) throws Exception {
        BufferedReader input = new BufferedReader(new InputStreamReader(System.in, "UTF-8"));
        String expression;
        while ((expression = input.readLine()) != null) {
            String source = "void f() { var result = " + expression + "; }";
            DartLexer lexer = new DartLexer(CharStreams.fromString(source));
            final int[] errors = {0};
            BaseErrorListener listener = new BaseErrorListener() {
                @Override public void syntaxError(Recognizer<?, ?> r, Object s, int l, int c,
                                                   String m, RecognitionException e) { ++errors[0]; }
            };
            lexer.removeErrorListeners();
            lexer.addErrorListener(listener);
            DartParser parser = new DartParser(new CommonTokenStream(lexer));
            parser.removeErrorListeners();
            parser.addErrorListener(listener);
            parser.startSymbol();
            System.out.println(errors[0] == 0 ? "1" : "0");
        }
    }
}
