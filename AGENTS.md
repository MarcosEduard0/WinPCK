# WinPCK

Leia explicitamente o [AGENTS.md central](<../../AGENTS.md>) antes de alterar este repositório, mesmo aberto sozinho no VS Code. Resolva o link a partir deste arquivo, não do diretório corrente. Se não existir, use `PW_WORKSPACE_ROOT/AGENTS.md` quando a variável estiver definida, ou procure `Programas PW/AGENTS.md` entre ancestrais e seus irmãos. Informe se o catálogo estiver indisponível e continue nas partes independentes.

## Contexto e estrutura

Visualizador e ferramenta de leitura, extração e criação de pacotes PCK. C++20, Win32/GDI+, DLL nativa e projetos Visual Studio.

- `WinPCK/`: executável, recursos/IDs e UI, incluindo o tema.
- `PckDll/PckClass/`: índice, leitura, extração e escrita de pacotes; `PckDll/WinPCK_dll.vcxproj`: biblioteca.
- `base64/`, `zlib/`, `libdeflate/`, `MiscFuncs/`, `tlib/`, `VC-LTL/`: auxiliares e dependências locais.
- `dlltester/`: consumidor de teste da DLL; `tests/`: smoke de UI nativa e fixture sintética.
- `Documents/` e `README.md`: referências; `Config/` e `pck.ini`: configuração.

Preserve IDs de recursos, ABI/exportações da DLL, configurações de pacote e convenções C++ existentes. Mantenha DLL e executável da mesma arquitetura. Preserve CRLF em arquivos de recursos; não altere o motor PCK como consequência de uma mudança visual. O submódulo do PckMerge é outro checkout/revisão: mudanças aqui não o atualizam automaticamente.

## Compilar e testar

Windows, Visual Studio 2022/2026 com desktop C++ e Windows SDK. Os projetos usam `$(DefaultPlatformToolset)`; não fixe toolset ausente. No Developer PowerShell, na raiz:

```powershell
msbuild WinPCK_2022.sln /t:Build /p:Configuration=Debug /p:Platform=x64
```

Saída: `Debug/WinPCK_x64.exe` junto de `pckdll_x64.dll`. Para o smoke de UI, compile Debug x64 com a propriedade adicional `/p:WinPckUiSmokeTest=true` e execute `python tests/dark_ui_smoke.py`. Ele cria seu próprio PCK em `build/`; confira o resultado e as capturas. Esse teste de UI não homologa todas as variantes PCK. Consulte o README para suporte declarado e confirme o formato da entrada ao mexer no parser.
