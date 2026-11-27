import java.io.*;
import org.antlr.v4.runtime.*;

public class ProbeLote {
    private static boolean valida(CharStream fonte) {
        DartLexer lexer = new DartLexer(fonte);
        final int[] erros = {0};
        BaseErrorListener listener = new BaseErrorListener() {
            @Override public void syntaxError(Recognizer<?, ?> r, Object s, int l, int c,
                                               String m, RecognitionException e) { ++erros[0]; }
        };
        lexer.removeErrorListeners();
        lexer.addErrorListener(listener);
        DartParser parser = new DartParser(new CommonTokenStream(lexer));
        parser.removeErrorListeners();
        parser.addErrorListener(listener);
        parser.startSymbol();
        return erros[0] == 0;
    }

    public static void main(String[] args) throws Exception {
        if (args.length > 0) {
            for (String caminho : args) {
                System.out.println(valida(CharStreams.fromFileName(caminho)) ? "1" : "0");
            }
            return;
        }
        BufferedReader input = new BufferedReader(new InputStreamReader(System.in, "UTF-8"));
        String expression;
        while ((expression = input.readLine()) != null) {
            String source = "void f() { var result = " + expression + "; }";
            System.out.println(valida(CharStreams.fromString(source)) ? "1" : "0");
        }
    }
}
