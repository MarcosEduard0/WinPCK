# Interface da janela principal

A janela principal usa controles nativos do Windows com uma camada visual em
`WinPCK/ModernUi.cpp` e `WinPCK/ModernUi.h`. Os comandos continuam ligados às
operações existentes do WinPCK e da DLL.

- Barra de ações com ícones vetoriais, textos em português e quebra em duas linhas.
- Fundo uniforme na barra; somente a ação principal e o botão sob o mouse têm destaque.
- Painel inicial com botão para abrir e suporte ao arrastar e soltar existente.
- Busca: `Ctrl+F` posiciona o cursor, `Enter` executa e `Esc` limpa e retorna à raiz.
- A busca mantém a regra existente: procura o trecho digitado no caminho completo,
  diferenciando maiúsculas de minúsculas. Não usa expressões regulares.
- Nome do pacote acima da lista; tamanho do pacote, quantidade e mensagens no rodapé.
- Os quatro campos reais da lista foram preservados: nome, tamanho atual, tamanho
  compactado e taxa. Nenhuma data de modificação foi inventada.

A imagem central utiliza o PNG original de 440 × 440 pixels, incorporado ao
executável. O desenho preserva a proporção, desconsidera as margens transparentes
e usa redução de alta qualidade. A caixa aparece com até 200 pixels de largura,
adaptando o tamanho e os espaçamentos quando a janela é reduzida.

Esta primeira etapa moderniza a janela principal. Os diálogos de compressão,
propriedades, reconstrução, visualização e registro de operações mantêm sua estrutura.

Para executar, abra `WinPCK_2022.sln`, escolha `Debug | x64`, defina `WinPCK` como
projeto de inicialização e pressione `F5`.

Ao validar o botão central, confira também qual controle recebe o clique na posição
dele, na janela normal, após redimensionar e depois de fechar um pacote. Acionar
`BM_CLICK` diretamente não detecta uma lista sobreposta ao botão.
