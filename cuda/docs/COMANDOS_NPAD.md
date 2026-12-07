# Executar Gray-Scott CUDA no NPAD

Substitua cada marcador em maiúsculas pelos valores da sua conta ou do ambiente confirmado pelo NPAD. A porta 4422 é a do exemplo da apresentação. Use a porta atribuída ao seu acesso.

## 1. Confirmar o acesso

| Comando | O que faz | Origem |
| --- | --- | --- |
| `ssh -p PORTA_NPAD USUARIO@HOST_NPAD` | Abre uma sessão no NPAD. A tela de login do exemplo mostra um resumo de ocupação das partições. | PaScal Suite, p. 8 |
| `exit` | Retorna ao terminal local para transferir o projeto, se for usar SCP ou rsync. | Shell genérico |

## 2. Transferir o projeto

Escolha Git se houver repositório acessível do NPAD, ou SCP/rsync a partir do computador local.

| Comando | O que faz | Origem |
| --- | --- | --- |
| `ssh -p PORTA_NPAD USUARIO@HOST_NPAD` | Reabre a sessão para usar Git. | PaScal Suite, p. 8 |
| `git clone URL_REPOSITORIO ~/gray-scott` | Cria a cópia remota na primeira transferência via Git. | Git genérico |
| `git -C ~/gray-scott pull` | Atualiza uma cópia Git já existente, em uma sessão remota. | Git genérico |
| `scp -r -P PORTA_NPAD CAMINHO_LOCAL_PROJETO USUARIO@HOST_NPAD:~/` | Envia a pasta a partir do terminal local. Nesse caso, use o nome da pasta transferida no próximo `cd`. | Transferência por SCP adaptada do PaScal Suite, p. 12 |
| `rsync -av -e 'ssh -p PORTA_NPAD' CAMINHO_LOCAL_PROJETO/ USUARIO@HOST_NPAD:~/gray-scott/` | Alternativa local para sincronizar os arquivos com a pasta remota. | Linux/SSH genérico |

## 3. Descobrir o ambiente

| Comando | O que faz | Origem |
| --- | --- | --- |
| `ssh -p PORTA_NPAD USUARIO@HOST_NPAD` | Entra no NPAD após a transferência local. Pule se a sessão Git ainda estiver aberta. | PaScal Suite, p. 8 |
| `cd ~/gray-scott` | Entra na raiz da cópia remota. | Shell genérico |
| `bash scripts/00_descobrir_ambiente.sh` | Lista módulos relacionados a CUDA e compiladores, consulta partições conforme preenchimento e imprime diagnósticos de GPU e compilador quando disponíveis. | `module available` vem do PaScal Suite, p. 9. O restante da descoberta está descrito abaixo. |

Preencha `CONSULTA_PARTICOES_GPU` em `scripts/00_descobrir_ambiente.sh` com o comando de consulta e argumentos confirmados no NPAD, um argumento por item Bash, e rode o script novamente. A p. 8 mostra a visão do login. Os PDFs consultados não especificam a consulta detalhada partição/nó com GPU. A saída de `nvidia-smi` depende de acesso a uma GPU e `nvcc --version` depende de o compilador estar no `PATH`. Ambos são diagnósticos pedidos no `prompt`.

Use a lista de módulos para preencher `MODULO_CUDA` e, se necessário, `MODULO_COMPILADOR` em `scripts/01_compilar.sh`. Confirme a arquitetura correta para preencher `ARCH_GPU`. Em `scripts/02_rodar_job.sh`, configure `PARTICAO`, `RECURSO_GPU` e `TEMPO_LIMITE` para a fila autorizada. Passe as opções confirmadas como itens Bash no vetor `RECURSO_GPU`. Os nomes e valores do tutorial PaScal pertencem ao seu exemplo de CPU.

## 4. Compilar e fazer o teste de fumaça

| Comando | O que faz | Origem |
| --- | --- | --- |
| `bash scripts/01_compilar.sh` | Carrega os módulos, compila os dois binários CUDA com nvcc e constrói os utilitários em C. | Módulos no PaScal Suite, pp. 9–10. `nvcc`, arquitetura e integração com o compilador host seguem o `prompt` e a configuração local. |
| `bash scripts/02_rodar_job.sh fumaca` | Submete o teste com grade 32 × 32, três passos e comparação com a referência sequencial. Anote o ID retornado. | Submissão com `sbatch` e ID no PaScal Suite, pp. 10–11. |
| `cat ID_JOB.out` | Lê a saída e identifica o diretório de resultados. | PaScal Suite, p. 11 |
| `cat ID_JOB.err` | Lê os erros do teste. | PaScal Suite, p. 11 |
| `cat DIRETORIO_RESULTADOS/ref_vs_base.csv` | Confere os erros da base contra a referência. | Shell genérico |
| `cat DIRETORIO_RESULTADOS/ref_vs_otimizada.csv` | Confere os erros da variante otimizada contra a referência. | Shell genérico |

## 5. Submeter, acompanhar e cancelar

| Comando | O que faz | Origem |
| --- | --- | --- |
| `bash scripts/02_rodar_job.sh completo` | Submete os tamanhos 512, 1024 e 2048, com 500 passos em cada variante. | PaScal Suite, pp. 10–11 para o fluxo de submissão. |
| `COMANDO_CONSULTA_FILA ID_JOB` | Consulta a situação do ID retornado. Preencha o comando e ajuste os argumentos conforme o NPAD. | Placeholder. O tutorial acompanha a execução pelos logs. |
| `cat ID_JOB.out` | Encontra o diretório gerado pelo job. | PaScal Suite, p. 11 |
| `cat ID_JOB.err` | Lê o diagnóstico do job. | PaScal Suite, p. 11 |
| `COMANDO_CANCELAMENTO ID_JOB` | Cancela o job indicado quando necessário. Preencha o comando e ajuste os argumentos conforme o NPAD. | Placeholder. Cancelamento não aparece no exemplo. |

## 6. Trazer os resultados

| Comando | O que faz | Origem |
| --- | --- | --- |
| `exit` | Sai da sessão remota. | Shell genérico |
| `scp -r -P PORTA_NPAD USUARIO@HOST_NPAD:~/gray-scott/resultados ./` | Copia os CSVs e os binários para sua máquina. Ajuste o caminho remoto se a pasta tiver outro nome. | PaScal Suite, p. 12 |

## 7. Em caso de falha

| Comando | O que faz | Origem |
| --- | --- | --- |
| `bash scripts/01_compilar.sh > compilacao.log 2>&1` | Guarda a saída do compilador e dos módulos em arquivo. | Redirecionamento genérico do shell. |
| `cat compilacao.log` | Mostra o primeiro erro de compilação, de arquitetura ou de carregamento de módulo. | Shell genérico |
| `cat ID_JOB.err` | Mostra erros de GPU, recursos, execução ou comparação. Se a submissão falhar antes de retornar um ID, consulte a mensagem no terminal. | PaScal Suite, p. 11 |
| `cat ID_JOB.out` | Mostra o diretório e a etapa alcançada pelo job. | PaScal Suite, p. 11 |
