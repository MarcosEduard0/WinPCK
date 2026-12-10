# Interface da janela principal

A janela principal usa controles nativos do Windows com uma camada visual em
`WinPCK/ModernUi.cpp` e `WinPCK/ModernUi.h`. Os comandos continuam ligados às
operações existentes do WinPCK e da DLL.

- Tema claro por padrão; `Exibir > Tema escuro` alterna a aparência imediatamente,
  preservando o pacote aberto, a pasta, a seleção e a busca. A preferência fica em
  `WinPCK.ui.ini`, junto ao executável. A pasta precisa permitir gravação para
  guardar a escolha; se não permitir, a mudança vale para a sessão e o rodapé avisa.
- O tema escuro usa título nativo, menus e painéis em tons de grafite.
- O botão de tema na barra de ações mostra a próxima opção: lua e “Tema escuro”
  no modo claro; sol e “Tema claro” no modo escuro. Funciona também sem pacote aberto.
- Barra de ações com ícones vetoriais coloridos, textos em português e quebra em duas linhas.
- Fundo uniforme na barra; somente a ação principal e o botão sob o mouse têm destaque.
- Painel inicial com botão para abrir e suporte ao arrastar e soltar existente.
- Busca: `Ctrl+F` posiciona o cursor, `Enter` executa e `Esc` limpa e retorna à raiz.
- A busca mantém a regra existente: procura o trecho digitado no caminho completo,
  diferenciando maiúsculas de minúsculas. Não usa expressões regulares.
- Árvore de pastas carregada sob demanda; `Ctrl+B` recolhe ou expande o painel.
- Navegação por caminho clicável, voltar (`Alt+←`), avançar (`Alt+→`) e subir (`Alt+↑`).
- Lista com seis colunas: nome, tipo, tamanho atual, tamanho compactado, taxa e
  caminho interno. Tipos vêm da extensão e caminhos vêm dos registros do pacote.
- Nome e estado real do pacote acima da lista; tamanho, quantidade, resultado da
  busca e nome do formato reconhecido pela DLL no rodapé. O nome do formato pode
  ser, por exemplo, “Perfect World”; não há versão numérica fictícia.
- Linhas alternadas, seleção azul e ordenação pelos cabeçalhos, mantendo pastas primeiro.

A imagem central utiliza o PNG original de 440 × 440 pixels, incorporado ao
executável. O desenho preserva a proporção, desconsidera as margens transparentes
e usa redução de alta qualidade. A caixa aparece com até 200 pixels de largura,
adaptando o tamanho e os espaçamentos quando a janela é reduzida.

O tema moderniza a janela principal e seus menus de contexto. Os diálogos de compressão,
propriedades, reconstrução, visualização e registro de operações mantêm sua estrutura.

Para executar, abra `WinPCK_2022.sln`, escolha `Debug | x64`, defina `WinPCK` como
projeto de inicialização e pressione `F5`.

Ao validar o botão central, confira também qual controle recebe o clique na posição
dele, na janela normal, após redimensionar e depois de fechar um pacote. Acionar
`BM_CLICK` diretamente não detecta uma lista sobreposta ao botão.

## Regressão automatizada da busca

O teste nativo opcional é compilado somente em Debug, com a propriedade
`WinPckUiSmokeTest=true`. Uma compilação normal não inclui esse código.
Na pasta da solução, usando o Developer PowerShell do Visual Studio:

```powershell
MSBuild.exe WinPCK_2022.sln /m:1 /p:Configuration=Debug /p:Platform=x64 /p:WinPckUiSmokeTest=true
python tests/dark_ui_smoke.py
MSBuild.exe WinPCK_2022.sln /m:1 /p:Configuration=Debug /p:Platform=x64 /p:WinPckUiSmokeTest=false
```

O script usa apenas a biblioteca padrão do Python de 64 bits e gera um pacote
sintético em `build/dark-fixture`. Confere Enter, Esc, consulta de 255 caracteres,
seis colunas, tipo, caminho interno, contagem da busca, caminho da seleção e troca
de tema sem perda da busca e da seleção.
O relatório fica em `build/dark-native-smoke.log`; o hash do pacote deve permanecer igual.
