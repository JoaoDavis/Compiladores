set(entrada "${PASTA}/teste_cli.dart")
file(WRITE "${entrada}" "void main() {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "Linha \\| Tipo \\| Lexema"
   OR NOT saida MATCHES "Linha \\| Encontrado \\| Esperado \\| Mensagem"
   OR NOT saida MATCHES "Nenhum erro sintatico"
   OR NOT saida MATCHES "Resultado: sintaxe valida")
    message(FATAL_ERROR "CLI nao apresentou as tabelas e o resumo esperados: ${saida}")
endif()

file(WRITE "${entrada}" "void main( {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "\\| \\) \\| Token esperado ausente"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao diagnosticou o fechamento ausente: ${saida}")
endif()

file(WRITE "${entrada}" "§ void main() {}")
execute_process(COMMAND "${PROGRAMA}" "${entrada}"
    RESULT_VARIABLE status OUTPUT_VARIABLE saida)
if(NOT status EQUAL 0 OR NOT saida MATCHES "CARACTERE_INVALIDO"
   OR NOT saida MATCHES "Resultado: sintaxe invalida")
    message(FATAL_ERROR "CLI nao preservou o erro lexico: ${saida}")
endif()
