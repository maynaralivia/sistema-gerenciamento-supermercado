//bibliotecas que serao utilizadas
#include<stdio.h> //entrada e saida
#include<stdlib.h> //entrada e saida
#include<string.h> //manipulacao de strings
#include<ctype.h> //manipulacao de strings
#include<locale.h>//formatacao regional
#include<time.h>//captura e formatacao de datas
#include<float.h>//constantes
#include<limits.h>//constantes
#define TAM_NOME 50 //define o tamanho max para strings que armazenam nomes de produtos
#define TAM_CATEGORIA 50 //define o tamanho max para strings que armazenam nomes de categorias
#define CAPACIDADE_INICIAL 100 //def a qtd inicial de espacos alocados dinamicamente para os vetores de produtos e vendas
#define MAX_ITENS 100 //define o limite maximo de itens diferentes que podem ser inseridos em uma unica venda
#define VENDA_CONCLUIDA 1 //constante semantica que representa o status de uma venda finalizada com sucesso
#define VENDA_CANCELADA 0 //costante semantica que representa o status de uma venda que foi estornada/cancelada
#define TAM_DATA 11   // "DD/MM/AAAA" = 10 caracteres + '\0' define o tamanho exato para armazenar datas formatadas
#define LIMITE_VALOR_PAGO 1000000000.0 //estabelece um teto maximo para o valor pago pelo cliente durante o registro de uma venda
#define ARQ_PRODUTOS "produtos.txt" //define o nome padrao do arq onde o cadastro de produtos é salvo e carregado
#define ARQ_VENDAS "vendas.txt" //define o nome padrao do arq onde o historico de vendas é persistido 
#define ARQ_TEMP "temp_dados.tmp" //define o nome do arquivo temporadio utilizado para gravação segura 

typedef struct produto{ 
    int codigo; //identificador numerico unico do produto
    char nome[TAM_NOME]; //string que guarda o nome do produto
    char categoria[TAM_CATEGORIA]; //string que armazena a categoria
    double preco_custo;//guarda o quanto o supermercado pagou pelo produto
    double preco_venda;//guarda o valor cobrado do cliente
    int qtd_estoque; //qtd atual de unidades disponiveis no estoque
    int estoque_minimo; //limite minimo 
}produto;  

typedef struct item_venda{ //armazena as informações no momento da venda
    int codigo_produto; //guarda o codigo do produto vendido 
    char nome[TAM_NOME]; //guarda uma copia do nome no momento da venda 
    char categoria[TAM_CATEGORIA]; //guarda uma copia da categoria no momento da venda    '
    int quantidade; //quantidade de unidades desse produto compradas nessa venda especifica 
    double preco_unitario; //guarda uma copia do preco unitario
    double preco_custo; //guarda uma copia do preco de custo
}item_venda; 

typedef struct venda{
    int codigo; //numero da venda gerado automaticamente por proximoCodigoVenda
    time_t data; //armazena o tempo em segundos em que a venda foi concluida 
    item_venda itens[MAX_ITENS];//vetor de itens usando a constante MAX_ITENS
    int contador_itens; //controla quantas posicoes do vetor itens estao efetivamente  preenchidas naquela venda 
    double desconto;//percentual de desconto aplicado sobre o subtotal da venda
    double valor_total; //valor final a ser pago pelo cliente apos a aplicacao do desconto e arredondamento
    int status; // 0 - cancelada, 1 - concluída
    double valor_pago;//quantia entregue pelo cliente
    double troco; //diferenca devolvida ao cliente
}venda;  

//funcoes compartilhadas entre as  partes 
//função que formata a data para o formato DD/MM/AAAA
void formatarData(time_t t, char destino[]){//recebe o tempo em segundos e a string para saida 
    struct tm *info = localtime(&t);/*converte o time_t (segundos contados desde 1970) em uma struct tm(dia, mes, ano separados) usando localtime*/
    strftime(destino, TAM_DATA, "%d/%m/%Y", info);//converte em uma string formatafa
}
//função que retorna o dia da semana (0 = domingo, 1 = segunda-feira, ..., 6 = sábado)
int diaDaSemana(time_t t) {//recebe um time_t e retorna um  inteiro 
    struct tm *info = localtime(&t); //obtem o endereco de memoria onde a variavel t está guardada na biblioteca time.h
    return info->tm_wday;//ponteiro para uma estrutura que usa o operador para acessar o dia da semana
}

// Desenha uma linha para separar partes do menu
void desenhaBorda() {
    printf("===========================\n");
}

// Limpa o terminal (Windows usa "cls", Linux e Mac usam "clear")
void limpaTela() {
#ifdef _WIN32 //verifica se o codigo esta sendo compilado para windows
    system("cls"); //se sim, envia cls
#else
    system("clear");//se não, envia clear
#endif//fecha o bloco condicional do pre-processador 
}

// Descarta tudo o que sobrou digitado até o Enter
void limparBuffer() {
    int c;//declara uma variavel inteira c para conseguir representar corretamenteo valor negativo de EOF 
    while ((c = getchar()) != '\n' && c != EOF); //le cada caractere do teclado e os descarta ate encotrar uma \n ou EOF 
}

// Para o programa até o usuário apertar Enter
void pausar() {
    printf("\nPressione Enter para continuar...");
    limparBuffer();
}

//funcao para ler inteiros com tratamento de erro
// Lê um inteiro entre minimo e maximo, repetindo até o usuário digitar um valor válido
int lerInteiro(const char *mensagem, int minimo, int maximo) {//recebe a mensagem a ser exibida, o valor minimo e o valor maximo
    int valor; //variavel que vai armazenar o valor digitado pelo usuario
    int leu; //variavel que vai armazenar quantos valores foram lidos com sucesso

    do {
        printf("%s", mensagem); //exibe a mensagem para o usuário
        leu = scanf("%d", &valor); //devolve quantos valores foram lidos com sucesso    

        if (leu == EOF) { // a entrada de dados foi encerrada (Ctrl+Z no Windows, Ctrl+D no Linux)
            printf("\nEntrada de dados encerrada. Encerrando o sistema...\n");
            exit(0); // os dados ja foram salvos a cada operacao
        }

        limparBuffer(); //descarta o que sobrou no buffer de entrada

        if (leu != 1) { // Se não leu um inteiro, exibe mensagem de erro
            printf("Erro: digite apenas numeros.\n"); 
        } else if (valor < minimo || valor > maximo) { // Se o valor estiver fora do intervalo, exibe mensagem de erro
            printf("Erro: digite um valor entre %d e %d.\n", minimo, maximo); //exibe a mensagem de erro com o intervalo permitido
        }
    } while (leu != 1 || valor < minimo || valor > maximo); //repete enquanto não for digitado um valor válido

    return valor; //retorna o valor digitado pelo usuário
}

// Lê um decimal entre minimo e maximo, repetindo até o usuário digitar um valor válido
double lerDecimal(const char *mensagem, double minimo, double maximo){ //recebe o texto da pergunta marcado como const para n ser alterado, o menor  e o maior valor aceito
    double valor; //variavel para guardar o valor digitado pelo usuario
    int leu; //declara a variavel inteira que guardara o codigo de retorno da funcao scanf (indicando se a leitura teve suceso ou falhou)

    do {
        printf("%s", mensagem); //exibe o texto instrucional passado no parametro mensagem
        leu = scanf("%lf", &valor);//tenta ler um numero e guarda-lo no endereço de valor

        if (leu == EOF) { //verifica se o fluxo de entrada padrao foi fechado 
            printf("\nEntrada de dados encerrada. Encerrando o sistema...\n");
            exit(0); //encerra imediatamente o programa inteiro 
        }

        limparBuffer();

        if (leu != 1) { //verifica se o scanf falhou na converssao numerica (usuaario n digitou um numero)
            printf("Erro: digite apenas numeros.\n");
        } else if (valor < minimo || valor > maximo) { //verifica se ele esta fora da faixa permitida 
            printf("Erro: digite um valor entre %.2f e %.2f.\n", minimo, maximo);
        }
    } while (leu != 1 || valor < minimo || valor > maximo);//repete todo o bloco se a leitura n foi um numero ou se ficou abaixo do minimo ou acima do maximo 

    return valor;//quando o laco termina, significa que o numero é valido e esta dentro do intervalo, devolve valor para quem chamou a funcao 
}

// Lê um texto (com espaços) de até tamanho-1 caracteres, repetindo até ser válido.
// Devolve 1 se leu, 0 se a entrada acabou (fim do arquivo).
int lerTexto(const char *mensagem, char destino[], int tamanho) {//recebe a mensagem, o vetor onde o texto sera salvo (destino) e a capacidade total desse vetor 
    int valido;//flag que indica se o texto digitado passou por todas as validacoes

    do {
        valido = 1; //a funcao assume inicialmente que a entrada eh valida e muda para 0  caso alguma regra falhe
        printf("%s", mensagem);

        //le no maximo tamanho-1 caracteres do teclado e adiciona \0 no final
        if (fgets(destino, tamanho, stdin) == NULL) {//le  no maximo tamanho-1 caracteres do teclado(stdin) e adiciona o \0 ao final,
            destino[0] = '\0';//se fgets retornar NULL, garante uma string vazia e retorna 0
            return 0;
        }
        //  para remover o enter 
        size_t pos = strcspn(destino, "\n");//calcula o indice (pos) onde aparece a primeira \n dentro de destino
        if (destino[pos] == '\n') { //se o usuario apertou enter dentro do limite de caracteres,
            destino[pos] = '\0';//substitui o \n capturado pelo fgets pelo \0, limpando a string
        } else {
            int c = getchar();//n veio enter, olha para o proximo caractere
            if (c != '\n' && c != EOF) {//se o prox caractere n for o proprio enter, chama a funcao para descartar o excesso da linha 
                limparBuffer(); //para destacar orestante da linha
                printf("Erro: texto muito longo (maximo %d caracteres).\n", tamanho - 1);
                valido = 0;
            }
        }

        if (valido) { //so exetuca a checagem se o texto não tiver estourado o limite de caracteres
            int temConteudo = 0;//flag para verificar se existe ao menos um caractere visivel 
            for (int i = 0; destino[i] != '\0'; i++) {// percorre cada caractere da string
                if (!isspace((unsigned char)destino[i])) {//a funcao isspace identifica "  ", "\t","\n" o unsigned char evita comportamento indefinido com caracteres acentuados 
                    temConteudo = 1; //se encontrar qualquer casractere diferente de espaco, marca 1 e interrompe 
                    break;
                }
            }
            if (!temConteudo) {//se o usuario apenas apertou enter ou digitou varios espacos em branco, avisa o erro a invalida a leitura 
                printf("Erro: o texto nao pode ser vazio.\n");
                valido = 0;
            }
        }
    } while (!valido);//repete o processo se valido for 0

    return 1;//retorna 1 indicando leitura bem-sucedida e encerra 
}

//funcao que realiza a susbtituicao segura do arquivo com dados antigos pelo arquivo temporario já gravado
int substituirArquivo(const char *temporario, const char *definitivo) {//recebe o nome do arquivo temporario e o nome do arquivo final 
    if (rename(temporario, definitivo) == 0) { //tenta renomear diretamente o arquivo temp para o nome defnitivo, essa operação sobrescreve automaticamente o arquivo antigo, exceto em windows 
        return 1;//retorna 1 
    }
    remove(definitivo); //se a primeira tentativa falhou, esta linha apaga o arquivo antigo 
    if (rename(temporario, definitivo) == 0) {//tenta renomear o temporario novamente, agora que o antigo foi removido 
        return 1;//retorna 1
    }
    return 0;//se mesmo apos apagar o antigo n for possivel renomear, retorna 0 sinalizando falha 
}

// Le uma linha do arquivo e tira o \n (e \r) do final. Devolve 0 se acabou o arquivo.
int lerLinhaArquivo(FILE *f, char *destino, int tamanho){//declara a funcao que recebe o ponteiro do arquivo aberto, o vetor de caracteres onde o texto lido sera armazenado e o limite maximo de bytes
    if (fgets(destino, tamanho, f) == NULL) {//tenta ler ate tamanho-1 caracteres da proxima linha do arquivo f, se ja tiver chegado ao fim ou ocorrer erro,retorna NULL
        return 0;//sinaliza que não ha mais linhas para ler 
    }
    destino[strcspn(destino, "\r\n")] = '\0';//a funcao strcspn encontra a primeira ocorrencia de \r ou \n dentro da string destino e substitui esse caractere pelo \0, entregando uma string limpa sem quebras de linha no final 
    return 1;//indica que a linha foi lida e limpa com sucesso
}
// realiza uma busca linear no vetor dinamico para localizar a posicao de um produto pelo seu codigo numerico 
int buscarIndiceProdutoPorCodigo(produto *produtos, int total_produtos, int codigo) {//recebe o ponteiro para o vetor de struct, a qtd atual de produtos cadastrados e o codigo procurado
    for (int i = 0; i < total_produtos; i++) {//inicia um laco q percorre todas as posicoes validas do vetor
        if (produtos[i].codigo == codigo) {//compara o campo codigo do produto na posicao i com o codigo buscado 
            return i;//caso encontre, interrompe a funcao e devolve o indice i onde o produto esta armazenado 
        }
    }
    return -1;//se n encontrar, retorna -1 (um indice invalido em c, usado para indicar n encontrado) e encerra a funcao 
}
// Verifica se 'busca' aparece dentro de 'texto' ignorando maiusculas/minusculas
int contemTextoSemCase(const char *texto, const char *busca){//recebe duas strings costantes
    for (int i = 0; texto[i] != '\0'; i++){//laco externo que avanca caractere por caractere i ao longo de texto, testando cada posicao como um possivel ponto de correspondencia 
        int j = 0;//inicializa o indice que percorrera os caracteres de busca a partir da posicao i de texto 
        while (busca[j] != '\0' && texto[i + j] != '\0' && //laço interno que compara os caracteres lado a lado enquanto busca e texto nao tiver terminado 
               tolower((unsigned char)texto[i + j]) == tolower((unsigned char)busca[j])){ //tolower converte para minusculo
            j++;//enquanto coincidirem, incrementa j
        }
        if (busca[j] == '\0') {//se o laco interno avancou ate o \0 significa que todos os caracteres foram encontrado em sequencia 
            return 1; // Encontrou a substring completa
        }
    }
    return 0;//se todas as posicoes de texo foram testadas sem encontrar busca, retorna 0
}
// Compara duas strings ignorando maiusculas/minusculas (funciona como strcmp)
// Retorna < 0 se s1 < s2, 0 se forem iguais, > 0 se s1 > s2
int compararStringsSemCase(const char *s1, const char *s2) {//recebe dois ponteiros para strings constantes para garantir que a funcao apenas as leia, sem modificar
    int i = 0;
    while (s1[i] != '\0' && s2[i] != '\0') {//inicia um laco que continua enquanto nenhuma das duas strings tiver chegado a \0 
        char c1 = (char)tolower((unsigned char)s1[i]);//pega o caractere atual de s1 converte para unsigned char e transforma em minusculo com tolower, guarda o resultado em c1
        char c2 = (char)tolower((unsigned char)s2[i]);//o mesmo processo de s1
        if (c1 != c2) {//compara os dois caracteres, assim que encontra a primeira posicao onde diferem, interormpe a funcao 
            return c1 - c2;//retorna seus valores numericos nas tabela ascii se c1 vier antes de c2 no alfabeto, retorna um valor negativo, se vier depois, um valor positivo 
        }
        i++;//se forem iguais, incrementa i para testar o proximo par
    }
    return (unsigned char)s1[i] - (unsigned char)s2[i];//executada quando o laco termina, pq pelo menos uma das strings atingiu o fim 
}
// Garante que o texto termina em '\0' dentro do vetor (evita ler fora dele)
void garantirFimDeString(char texto[], int tamanho) {
    texto[tamanho - 1] = '\0'; // a ultima posicao sempre vira o terminador
}
//funcoes auxiliares de produtos 
// Exibe os dados completos de um unico produto
void exibirDetalhesProduto(produto p) {//declara a funcao sem retorno recebendo uma copia da struct produto chamada p 
    desenhaBorda();
    printf("Codigo:         %d\n", p.codigo);//exibe o codigo inteiro do produto 
    printf("Nome:           %s\n", p.nome);//exibe a string armazenada no campo nome 
    printf("Categoria:      %s\n", p.categoria);//exibe a string armazenada no campo categoria
    printf("Preco de custo: R$ %.2f\n", p.preco_custo);//exibe o preco de custo com duas casas decimais
    printf("Preco de venda: R$ %.2f\n", p.preco_venda);//exibe o preco de venda com duas casas decimais
    printf("Estoque atual:  %d unidades\n", p.qtd_estoque);//exibe a qtd atual em estoque
    printf("Estoque minimo: %d unidades\n", p.estoque_minimo);//exibe o limite minimo 
    desenhaBorda();
}

// Ordena o vetor manualmente usando Selection Sort
// criterio: 1 = codigo, 2 = nome, 3 = preco de venda
void ordenarProdutos(produto *produtos, int total_produtos, int criterio) {//funcao que modifica diretamente o veotr original produtos, percorrendo total_produtos conforme o criterio escolhido 
    for (int i = 0; i < total_produtos - 1; i++) {//laco que vai ate produtos-1, pq qnd os n-1 primeiros elementos estao ordenados, o ultimo automaticamente esta no lugar certo 
        int indice_menor = i;//assume inicialmente que o menor produto da parte ainda n ordenada esta em i 

        for (int j = i + 1; j < total_produtos; j++) {//laco que varre todos os elementos seguintes em busca de algum produto menor do que aquele apontado pelo indice_menor 
            int deve_trocar = 0;//flag zerada a cada iteracao para indicar se o produto j deve substituir indice_menor como novo menor 

            if (criterio == 1) {//verifica se o codigo numerico do produto j eh menor que o do menor atual, se for, ativa deve_trocar=1
                if (produtos[j].codigo < produtos[indice_menor].codigo) {
                    deve_trocar = 1;
                }
            } else if (criterio == 2) {//chama a funcao auxiliar para comparar os nomes em ordem alfabetica ignorando maiusculas/minusculas
                if (compararStringsSemCase(produtos[j].nome, produtos[indice_menor].nome) < 0) {
                    deve_trocar = 1;
                }
            } else if (criterio == 3) {//verificase o preco_venda do produto j eh menor que o do menor atual; se sim, marca deve_trocar=1 
                if (produtos[j].preco_venda < produtos[indice_menor].preco_venda) {
                    deve_trocar = 1;
                }
            }

            if (deve_trocar) {//verifica se deve_trocar foi ativado em algum dos criterios e atualiza indice_menor para apontar a posicao j 
                indice_menor = j;
            }
        }

        // Faz a troca apenas uma vez ao final da varredura
        if (indice_menor != i) {//verifica se encontrou algum elemento menor em outra posicao, se ja estava na posicao certa, nao faz nada 
            produto temp = produtos[i];//realiza a troca completa das duas structs na memoria utilizando uma variavel temporaria 
            produtos[i] = produtos[indice_menor];
            produtos[indice_menor] = temp;
        }
    }
}
// PRODUTOS
// Retorna 1 se os campos do produto fazem sentido (>= funciona como filtro de NaN tambem)
int produtoValido(const produto *p){//funcao que recebe um ponteiro constante para uma struct
    return p->codigo >= 1 && p->qtd_estoque >= 0 && p->estoque_minimo >= 0 && //condicoes para o produto ser valido código maior ou igual a 1, estoque atual e estoque mínimo n negativos, e preços de custo e venda não negativos 
           p->preco_custo >= 0.0 && p->preco_venda >= 0.0; //retorna 1 somente se todas as condicoes forem verdadeiras simultaneamente 
}
//valida a integridade de uma venda completa e de cada um dos seus itens
int vendaValida(const venda *v){//recebe um ponteiro cosntante para uma struct 
    if (v->codigo < 1 || v->contador_itens < 0 || v->contador_itens > MAX_ITENS) return 0;//rejeita a venda se o codigo for menor, se a qtd de itens for negativa ou se ultrapassar a capacidade maxima do vetor
    if (v->status != VENDA_CONCLUIDA && v->status != VENDA_CANCELADA) return 0;//garante q o campo status seja exclusivamente 1 ou 0 
    if (!(v->desconto >= 0.0 && v->desconto <= 100.0)) return 0;//verifica se o percentual de desconto esta entre 0 e 100 
    if (!(v->valor_total >= 0.0 && v->valor_pago >= 0.0 && v->troco >= 0.0)) return 0;//asseguram que o total, o valor pago e o troco seja, numeros validos e nao negativos

    for (int i = 0; i < v->contador_itens; i++){//inicia um laco para inspencionar individualmente cada item registrado dentro da venda 
        if (v->itens[i].codigo_produto < 1 || v->itens[i].quantidade < 1) return 0;//rejeita se algum item tiver codigo invalido ou qtd vendida menor q 1
        if (!(v->itens[i].preco_unitario >= 0.0 && v->itens[i].preco_custo >= 0.0)) return 0;//renjeita se o preco unitario ou o preco de usto do item for negativo 
    }
    return 1;
}

// Valida todos os produtos carregados e confere se nao ha codigos repetidos
int validarProdutosCarregados(produto *produtos, int total_produtos){//recebe o vetor produtos e a qtd de registros lidos
    for (int i = 0; i < total_produtos; i++) {//percorre cada produto carregado do indice 0 ate total_produtos-1
        garantirFimDeString(produtos[i].nome, TAM_NOME);//chama a funcao auxiliar que forca o caractere na ultima posicao dos vetores nome e categoria evitando leitura fora dos limites da string
        garantirFimDeString(produtos[i].categoria, TAM_CATEGORIA);
        if (!produtoValido(&produtos[i])) return 0;//passa o endereco do produto atual para produtoValido(), se retornar 0, aborta a funcao 
        for (int j = 0; j < i; j++) { // laco interno que compara o codigo do produto atual com todos os produtos anteriores, se encontrar, retorna 0 para impedir a duplicidade de chaves primarias 
            if (produtos[j].codigo == produtos[i].codigo) return 0;
        }
    }
    return 1;//retorna 1 indicando que toda a base de produtos carregada esta integra 
}
// Valida todas as vendas carregadas e confere se nao ha codigos repetidos
int validarVendasCarregadas(venda *vendas, int total_vendas){//funcao que recebe o vetor dinamico e o total de registros carregados
    for (int i = 0; i < total_vendas; i++) {//laço que inspeciona cada venda i do historico carregado 
        for (int j = 0; j < vendas[i].contador_itens && j < MAX_ITENS; j++) {
            garantirFimDeString(vendas[i].itens[j].nome, TAM_NOME); // Protege strings dos itens
            garantirFimDeString(vendas[i].itens[j].categoria, TAM_CATEGORIA);
        }
        if (!vendaValida(&vendas[i])) return 0; // passa o endereco da venda atual para a funcao vendaValida() que verifica se o codigo, status, descontos, totais e itens tem valores logicos 
        for (int j = 0; j < i; j++) {  // compara o codigo da venda atual i com o de todas as vendas anteriores, se encontrar duplicado, retorna 0 
            if (vendas[j].codigo == vendas[i].codigo) return 0;
        }
    }
    return 1;//se todas as vendas passaram por todas as verificacoes sem erros, retorna 1 
}

//cria uma copia de seguranca do arquivo original caso ele apresente erros, evitando que o ssitema sobrescreva e destrua os dados antigos na proxima gravacao 
void preservarArquivoCorrompido(const char *nome_arquivo){//recebe o nome do arquivo problematico 
    char nome_novo[80];//declara um vetor de 80 caracteres para montar o novo nome do arquivo de backup
    snprintf(nome_novo, sizeof(nome_novo), "%s.corrompido", nome_arquivo);//formata o novo nome com seguranca concatenando .corrompido ao final do nome original 
    remove(nome_novo); // exclui um eventual arquivo .corrompido de uma falha anterior 
    if (rename(nome_arquivo, nome_novo) == 0) {//renomeia o arquivo defeituoso para o nome de backup
        printf("O arquivo original foi guardado como \"%s\".\n", nome_novo);//se tiver sucesso, exibe uma mensagem informando que o arq original foi preservado
    }
}
//grava todo o vetor de produtos em memoria para o disco usando uma estrategia de arquivo temporario para evitar perda de dados 
int salvarProdutos(const produto *produtos, int total_produtos){//recebe o vetor de produtos e o total de itens 
    FILE *f = fopen(ARQ_TEMP, "w");//abre ou cria o arq temporario em modo de escrita 
    if (f == NULL) {//verifica se o SO conseguiu abrir o arquivo, se falhou, exibe um aviso 
        printf("Aviso: nao foi possivel salvar os produtos.\n");
        return 0;
    }

    fprintf(f, "%d\n", total_produtos);//escreve na primeira linha do arquivo a qtd total de produtos que serao gravados logo abaixo
    for (int i = 0; i < total_produtos; i++) {//inicia um laco para gravar cada protudo cadastrado
        fprintf(f, "%d\n%s\n%s\n%.6f %.6f %d %d\n",//escreve os dados do produto i em 4 linhas distintas
            produtos[i].codigo, produtos[i].nome, 
            produtos[i].categoria, 
            produtos[i].preco_custo, 
            produtos[i].preco_venda,
            produtos[i].qtd_estoque,
            produtos[i].estoque_minimo);
    }

    // so troca o arquivo antigo se o temporario foi gravado por inteiro
    if (fclose(f) != 0 || !substituirArquivo(ARQ_TEMP, ARQ_PRODUTOS)) {//fecha o arquivo temporario e chama substituirArquivo() para renomear
        printf("Aviso: falha ao gravar o arquivo de produtos.\n");//se falhar, avisa
        return 0;
    }
    return 1;//confirma a gravacao completa e encerra a funcao 
}

// Le um produto do arquivo. Devolve 1 se leu completo, 0 se faltou algo.
int lerProdutoDoArquivo(FILE *f, produto *p) {//recebe o ponteiro do arquivo f ja aberto para leitura e o ponteiro p onde os dados lidos serao armazenados 
    char linha[256];//cria um buffer temporario para cada linha do arquivo antes de converte-la

    if (!lerLinhaArquivo(f, linha, sizeof(linha)) || sscanf(linha, "%d", &p->codigo) != 1) return 0; //le a primeira linha do registro e extrai o inteiro codigo via sscanf
    if (!lerLinhaArquivo(f, linha, sizeof(linha))) return 0;//le a 2 linha do registro e copia com seguranca para p->nome usando snprint
    snprintf(p->nome, TAM_NOME, "%s", linha);
    if (!lerLinhaArquivo(f, linha, sizeof(linha))) return 0;//le  a 3 linha e a copia com seguranca
    snprintf(p->categoria, TAM_CATEGORIA, "%s", linha);
    if (!lerLinhaArquivo(f, linha, sizeof(linha)) || //le a 4 linha para extrair exatamente os 4 valores numericos, se falhar retorna 0 
        sscanf(linha, "%lf %lf %d %d", &p->preco_custo, &p->preco_venda,
               &p->qtd_estoque, &p->estoque_minimo) != 4) return 0;
    return 1;
}

// Carrega os produtos ao iniciar. Se o arquivo nao existe (primeira execucao), comeca vazio.
// Devolve 1 se esta tudo certo, 0 se houve problema.
int carregarProdutos(produto **produtos, int *total_produtos, int *capacidade_produtos){//funcao recebendo un ponteiro duplo, necessario para alterar o endereco do vetor no main() caso o realloc precise  move-lo na memoria e ponteiros simples 
    FILE *f = fopen(ARQ_PRODUTOS, "r");//tenta abrir o arquivo em modo de leitura 
    if (f == NULL) {//se o arquivo ainda n existir, retorna 1 oara q o sistema comece normalmente sem produtos 
        return 1;
    }

    char linha[256];//declara o buffer temporario de leitura e a variavel qtd, q guardara o numero de produtos anunciado no cabecalho do arquivo
    int qtd;
    if (!lerLinhaArquivo(f, linha, sizeof(linha)) || sscanf(linha, "%d", &qtd) != 1 || qtd < 0){//le a 1linha do arquivo e tenta extrair um inteiro n negativo para qtd
        printf("Aviso: arquivo de produtos invalido. Iniciando sem produtos.\n");//se houver erro, exibe um aviso e fecha o arquivo 
        fclose(f);
        preservarArquivoCorrompido(ARQ_PRODUTOS);//renomeia o arquivo original para .corrompido via funcao 
        return 0;
    }
    // se o arquivo tem mais produtos que a capacidade atual, aumenta o vetor
    if (qtd > *capacidade_produtos){//verifica se a qtdde produtos no arquivo ultrapassa a capacidade inicial alocada (100)
        produto *temp = realloc(*produtos, qtd * sizeof(produto));//solicita ao sistemaoperacional a ampliacao do bloco de memoria para comportar exatamente qtd struct produto,guardando o novo enderenco em temp
        if (temp == NULL) {//se faltar memoria RAM, exibe erro, fecha o arquivo e retorna 0 
            printf("Erro: memoria insuficiente para carregar os produtos.\n");
            fclose(f);
            return 0;
        }
        *produtos = temp;//atualiza o ponteiro original no main() e registra a nova capacidade do vetor 
        *capacidade_produtos = qtd;//atualiza o ponteiro original no main e registra a nova capacidade do vetor 
    }

    int lidos = 0;//inicializa o contador de produtos efetivamente lidos com sucesso 
    while (lidos < qtd && lerProdutoDoArquivo(f, &(*produtos)[lidos])) {//laco q le os produtos um por um
        lidos++;
    }
    fclose(f);//fecha o arquivo produtos.txt apos concluir a leitura 

  if (lidos != qtd) {//confere se a quantidade de produtos lidos bate com o total anunciado na 1 linha do arquivo
        printf("Aviso: arquivo de produtos incompleto (%d de %d lidos).\n", lidos, qtd);//se o arquivo tiver sido cortado no meio, exie quantos foram lidos
        preservarArquivoCorrompido(ARQ_PRODUTOS);//preserva o arquivo corrompido, zera o total de produtos e retorna 0 
        *total_produtos = 0;
        return 0;
    }
    if (!validarProdutosCarregados(*produtos, qtd)){//para verificar se ha codigos repetidos, valores negativos ou NaN
        printf("Aviso: arquivo de produtos com dados invalidos.\n");//avisa se encontrar inconsistencia 
        preservarArquivoCorrompido(ARQ_PRODUTOS);//faz backup do arquivo corrompido
        *total_produtos = 0;//zera o total e retorna 0 
        return 0;
    }
    *total_produtos = qtd;//se tudo ocorreu sem erros, atualiza o total com a quantidade carregada, retorna 1 e encerra a funcao 
    return 1;
}
//funcao responsavel pelo cadastro de produtos no sistema
void cadastrarProduto(produto **produtos, int *total_produtos, int *capacidade_produtos){//recebe ponteiro duplo para caso o vetor precise mudar de endereco na memoria 
    limpaTela();
    desenhaBorda();
    printf("     CADASTRAR PRODUTO\n");
    desenhaBorda();
    // verifica se o vetor atingiu a capacidade maxima e dobra o tamanho
    if (*total_produtos == *capacidade_produtos){//verificar se o vetor esta cheio
        int nova_capacidade = (*capacidade_produtos) * 2;//caso esteja, dobra a capacidade 
        produto *temp = realloc(*produtos, nova_capacidade * sizeof(produto));//solicita mais memoria via realloc 

        if (temp == NULL) {//se não houver mais espaco na memoria,avisa o erro, pausa e encerra a funcao 
            printf("Erro: memoria insuficiente para cadastrar novos produtos.\n");
            pausar();
            return;
        }
        *produtos = temp;//atualiza *produtos e *capacidade_produtos 
        *capacidade_produtos = nova_capacidade;
    }
    produto novo;//declara uma struct temporaria novo para preencher os dados antes de inseri-los 
    // garante que o codigo seja unico (requisito obrigatorio)
    int codigo_existente;
    do {//laco para ler o codigo 
        novo.codigo = lerInteiro("Codigo do produto: ", 1, INT_MAX);//le de 1 ate o maximo 
        codigo_existente = buscarIndiceProdutoPorCodigo(*produtos, *total_produtos, novo.codigo);//consulta
        if (codigo_existente != -1) {//se retornar diferente de -1, significa que o codigo ja esta em uso 
            printf("Erro: ja existe um produto cadastrado com o codigo %d.\n", novo.codigo);
        }
    } while (codigo_existente != -1);
    // leitura validada dos demais campos
    lerTexto("Nome do produto: ", novo.nome, TAM_NOME);
    lerTexto("Categoria: ", novo.categoria, TAM_CATEGORIA);
    novo.preco_custo = lerDecimal("Preco de custo (R$): ", 0.01, DBL_MAX);
    novo.preco_venda = lerDecimal("Preco de venda (R$): ", 0.01, DBL_MAX);

    if (novo.preco_venda < novo.preco_custo) {//exibe um alerta caso o preco de venda seja menor que o de custo 
        printf("Aviso: o preco de venda esta menor que o preco de custo.\n");
    }
    novo.qtd_estoque = lerInteiro("Quantidade inicial em estoque: ", 0, INT_MAX);//exibe a quantidade inicial 
    novo.estoque_minimo = lerInteiro("Estoque minimo: ", 0, INT_MAX);//exibe a quantidade minima 

    // salva na proxima posicao livre e incrementa o total
    (*produtos)[*total_produtos] = novo;//copia a struct novo para a proxima posicao livre
    (*total_produtos)++;//incrementa 
    salvarProdutos(*produtos, *total_produtos);//persiste imediatamente no arquivo produtos.txt

    printf("\nProduto cadastrado com sucesso!\n");
    pausar();
}
void listarProdutos(produto *produtos, int total_produtos){//recebe ponteiro simples, pois nao altera o tamanho do vetor
    limpaTela();
    desenhaBorda();
    printf("       LISTAR PRODUTOS\n");
    desenhaBorda();

    if (total_produtos == 0) {//se nao houver produtos cadastrados, avisa
        printf("Nenhum produto cadastrado no sistema.\n");
        pausar();
        return;
    }
    //permite que o usuario escolha o criterio de ordenacao 
    printf("Ordenar listagem por:\n");
    printf("1. Codigo (crescente)\n");
    printf("2. Nome (ordem alfabetica)\n");
    printf("3. Preco de venda (menor para maior)\n");
    printf("0. Voltar\n");
    desenhaBorda();
    //le a escolha 
    int criterio = lerInteiro("Escolha uma opcao: ", 0, 3);
    if (criterio == 0) return;

    ordenarProdutos(produtos, total_produtos, criterio);//chama a funcao de ordenacao para organizar o vetor em memoria 

    limpaTela();//limpa a tela novamente e imprime o cabecalho da tabela usando especificadores de largura fixa 
    printf("==================================================================================\n");
    printf("%-6s | %-24s | %-14s | %-9s | %-9s | %-7s\n",
           "COD", "NOME", "CATEGORIA", "CUSTO", "VENDA", "ESTOQUE");
    printf("==================================================================================\n");

    for (int i = 0; i < total_produtos; i++){//imprime cada produto em uma linha
        printf("%-6d | %-24.24s | %-14.14s | %9.2f | %9.2f | %7d\n",//garante o alinhamento 
               produtos[i].codigo,
               produtos[i].nome,
               produtos[i].categoria,
               produtos[i].preco_custo,
               produtos[i].preco_venda,
               produtos[i].qtd_estoque);
    }

    printf("==================================================================================\n");
    printf("Total de produtos listados: %d\n", total_produtos);//mostra o total de produtos listados 
    pausar();
}
//funcao para buscar o produto com codigo ou parte do nome 
void buscarProduto(produto *produtos, int total_produtos){//recebe o ponteiro para o vetor produtos e a quantidade total de itens cadastrados  
    limpaTela();
    desenhaBorda();
    printf("       BUSCAR PRODUTO\n");
    desenhaBorda();

    if (total_produtos == 0) {//verifica se o estoque esta vazio
        printf("Nenhum produto cadastrado no sistema.\n");//exibe o aviso 
        pausar();
        return;
    }
    //exibe as tres opcoes disponiveis 
    printf("1. Buscar por codigo\n");
    printf("2. Buscar por parte do nome\n");
    printf("0. Voltar\n");
    desenhaBorda();

    int opcao = lerInteiro("Escolha o tipo de busca: ", 0, 2);
    if (opcao == 0) return;//valida que seja um numero inteiro 

    if (opcao == 1) {
        int codigo = lerInteiro("Digite o codigo do produto: ", 1, INT_MAX);//solicita um codigo valido 
        int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, codigo);//chama a funcao auxiliar de busca linear,q devolve o indice do produto no vetor ou -1
        //idx indica a posicao especifica 
        if (idx == -1) {//se retornou -1, avisa  q n foi encontrado
            printf("\nProduto com codigo %d nao encontrado.\n", codigo);
        } else {
            printf("\nProduto encontrado:\n");
            exibirDetalhesProduto(produtos[idx]);//imprime a ficha completa do produto localizado 
        }
    } else {
        char termo[TAM_NOME];//declara um vetor de caracteres e le a palavra ou trecho digitado pelo usuario com validacao 
        lerTexto("Digite o nome (ou parte dele): ", termo, TAM_NOME);

        int encontrados = 0;
        printf("\nResultados da busca por \"%s\":\n", termo);//inicializa o contador de resultados e exibe cabecalho da listagem 

        for (int i = 0; i < total_produtos; i++) {//percorre todos os produtos do vetor e usa a funcao para verificcar se o termo aparece em qualquer posicao de produtos[i].nome
            if (contemTextoSemCase(produtos[i].nome, termo)) {//
                exibirDetalhesProduto(produtos[i]);//cada produto compativel tem seus detalhes
                encontrados++;//incrementa
            }
        }

        if (encontrados == 0){//ao final da varredura, informa se nenhum item correspondeu ao termo 
            printf("Nenhum produto encontrado com esse termo.\n");
        } else {
            printf("Total encontrado: %d produto(s).\n", encontrados);//mostraa qtd total de produtos encontrados 
        }
    }
    pausar();
}
//responsavel por localizar um produto pelo codigo e permitir a edicao interativa de seus campos cadastrais
void alterarProduto(produto *produtos, int total_produtos){//declara a funcao recebendo o ponteiro para o vetor e o total de produtos cadastrados 
    limpaTela();
    desenhaBorda();
    printf("   ALTERAR CADASTRO DE PRODUTO\n");
    desenhaBorda();

    if (total_produtos == 0) {//verifica se existem produtos cadastrados
        printf("Nenhum produto cadastrado no sistema.\n");//senao houver, informa o usuario 
        pausar();//pausa e encerra a funcao 
        return;
    }
    
    int codigo = lerInteiro("Digite o codigo do produto a alterar: ", 1, INT_MAX);//solicita o codigo numerico do item 
    int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, codigo);//buscar sua posicao (idx) no vetor 

    if (idx == -1) {//se o indice retornado for -1, avisa que o produto n existe,pausa e retorna ao menu anterior 
        printf("\nProduto com codigo %d nao encontrado.\n", codigo);
        pausar();
        return;
    }

    int opcao;//declara a variavel que armazena a esclha do campo a ser editado 
    do {//a cada repeticao do laco, limpa a tela e reexibe a ficha atualizada do produto, permitindo conferir imediatamente apos as alteracoes feitas 
        limpaTela();
        printf("Dados atuais do produto:\n");
        exibirDetalhesProduto(produtos[idx]);
        //exibe o menu de opcoes editaveis 
        printf("Qual campo deseja alterar?\n");
        printf("1. Nome\n");
        printf("2. Categoria\n");
        printf("3. Preco de custo\n");
        printf("4. Preco de venda\n");
        printf("5. Estoque minimo\n");
        printf("0. Concluir alteracoes\n");
        desenhaBorda();
        //le a opcao digitada garantindo que esteja entre 0 e 5 
        opcao = lerInteiro("Escolha uma opcao: ", 0, 5);

        switch (opcao) {
            case 1:
                lerTexto("Novo nome: ", produtos[idx].nome, TAM_NOME);//para sobrescrever o nome atual com validacao de tamanho
                printf("Nome atualizado!\n");
                break;
            case 2:
                lerTexto("Nova categoria: ", produtos[idx].categoria, TAM_CATEGORIA);//para atualizar a categoria 
                printf("Categoria atualizada!\n");
                break;
            case 3:
                produtos[idx].preco_custo = lerDecimal("Novo preco de custo (R$): ", 0.01, DBL_MAX);//le o novo valor, atribui e confirma 
                printf("Preco de custo atualizado!\n");
                break;
            case 4:
                produtos[idx].preco_venda = lerDecimal("Novo preco de venda (R$): ", 0.01, DBL_MAX);//le o novo valor, atribuiu e confirma 
                printf("Preco de venda atualizado!\n");
                break;
            case 5:
                produtos[idx].estoque_minimo = lerInteiro("Novo estoque minimo: ", 0, INT_MAX);//le o novo limite inteiro, atribui e confirma 
                printf("Estoque minimo atualizado!\n");
                break;
            case 0://nao executa nenhuma alteracao, apenas sai 
                break;
        }
    } while (opcao != 0);

    salvarProdutos(produtos, total_produtos); //assim que o usuario conclui as edicoes, grava imediatamente todas as modificaoes no arquivo 
    printf("\nAlteracoes finalizadas.\n");
    pausar();
}
//funcao para excluir produto 
void excluirProduto(produto *produtos, int *total_produtos){//declara a funcao sem retorno, recebendo o ponteiro para o vetor produtos e o ponteiro *total_produtos (necessario para descrementar o controlador total na main
    limpaTela();
    desenhaBorda();
    printf("       EXCLUIR PRODUTO\n");
    desenhaBorda();

    if (*total_produtos == 0) {//verifica se o cadastro esta vazio
        printf("Nenhum produto cadastrado no sistema.\n"); //caso esteja, avisa 
        pausar();
        return;
    }

    int codigo = lerInteiro("Digite o codigo do produto a excluir: ", 1, INT_MAX);//solicia o codigo numerico do item desejado 
    int idx = buscarIndiceProdutoPorCodigo(produtos, *total_produtos, codigo);//localiza seu indice no vetor 

    if (idx == -1){//se o indice retornado for -1, informa que o produto não existe, pausa e encerra a funcao 
        printf("\nProduto com codigo %d nao encontrado.\n", codigo);
        pausar();
        return;
    }

    printf("\nProduto localizado:\n");
    exibirDetalhesProduto(produtos[idx]);//mostra todos os dados do produto encontrado antes de apaga-lo para evitar exclusoes acidentais 

    int confirma = lerInteiro("Tem certeza que deseja excluir este produto? (1 - Sim / 2 - Nao): ", 1, 2);
    if (confirma == 2){//se o usuario digitar 2, cancela a operacao sem alterar o vetor nem o arquivo
        printf("\nExclusao cancelada.\n");
        pausar();
        return;
    }

    // Desloca todos os elementos posteriores uma posicao para a esquerda
    for (int i = idx; i < (*total_produtos) - 1; i++){//percorre o vetor a partir da posicao idx do item removido ate o penultimo elemento 
        produtos[i] = produtos[i + 1];//copiando cada elemento seguinte sobre a posicao atual i, sobrescrevendo o produto excluido e fechando o espaco vazio 
    }
    (*total_produtos)--;//reduz em 1 a qtd total de produtos ativos no sistema
    salvarProdutos(produtos, *total_produtos);//persiste imediatamente a nova lista no arquivo
    printf("\nProduto excluido com sucesso!\n");
    pausar();
}
//funcao para registrar entrada de mercadoria no estoque 
void entradaEstoque(produto *produtos, int total_produtos){//recebe o vetor para modificar a qtd em estoque do item e o total de produtos 
    limpaTela();
    desenhaBorda();
    printf("     ENTRADA DE ESTOQUE\n");
    desenhaBorda();

    if (total_produtos == 0){//verifica se existem produtos no cadastro
        printf("Nenhum produto cadastrado no sistema.\n");//caso contrario, informa e encerra 
        pausar();
        return;
    }

    int codigo = lerInteiro("Digite o codigo do produto: ", 1, INT_MAX);//solicita o codigo numerico do item e localiza sua posicao no vetor
    int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, codigo);

    if (idx == -1) {//se o indice retornado for -1, avisa que o produto nao existe, pausa e retorna ao menu 
        printf("\nProduto com codigo %d nao encontrado.\n", codigo);
        pausar();
        return;
    }

    printf("\nProduto: %s\n", produtos[idx].nome);//exibe o nome e o saldo atual do produto localizado  para conferencia 
    printf("Estoque atual: %d unidades\n", produtos[idx].qtd_estoque);
    desenhaBorda();

    //calcula quantas unidades ainda cabem na variavel inteira, antes de ultrapassaro valor 
    int espaco_disponivel = INT_MAX - produtos[idx].qtd_estoque;//solicita o codigo numerico do item e localiza sua posicao 
    if (espaco_disponivel <= 0){//se o estoque estiver no teto maximo, impede a operacao e evita que receba um limite que o inferior 
        printf("Erro: o estoque deste produto ja atingiu o limite maximo.\n");
        pausar();
        return;
    }

    int qtd_entrada = lerInteiro("Quantidade a adicionar: ", 1, espaco_disponivel);//le a qtd de entrada exigindo no minimo 1 unidade e no maximo o espaco disponivel 
    produtos[idx].qtd_estoque += qtd_entrada;//soma a entrada ao saldo atual do produto em memoria 
    salvarProdutos(produtos, total_produtos);//persiste imediamente o novo estoque no arquivo 

    printf("\nEntrada registrada com sucesso!\n");
    printf("Novo saldo em estoque: %d unidades\n", produtos[idx].qtd_estoque);//mostra o novo saldo atualizado 
    pausar();
}
//funcao para retirar mercadoria do estoque 
void baixaEstoque(produto *produtos, int total_produtos){//recebe o vetor e o total de itens de itens cadastrados 
    limpaTela();
    desenhaBorda();
    printf("   BAIXA / RETIRADA DE ESTOQUE\n");
    desenhaBorda();

    if (total_produtos == 0){//verifica se existem produtos cadastrados, caso nao haja, avisa o  usuario 
        printf("Nenhum produto cadastrado no sistema.\n");
        pausar();
        return;
    }

    int codigo = lerInteiro("Digite o codigo do produto: ", 1, INT_MAX);//solicita o codigo numerico do item e busca sua posicao 
    int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, codigo);

    if (idx == -1) {//seo indice for -1, avisa que o produto nao existe, pausa e retorna ao menu anterior 
        printf("\nProduto com codigo %d nao encontrado.\n", codigo);
        pausar();
        return;
    }

    printf("\nProduto: %s\n", produtos[idx].nome);//exibe o nome eo saldo atual do produto localizado para conferencia 
    printf("Estoque atual: %d unidades\n", produtos[idx].qtd_estoque);
    desenhaBorda();

    // Se o estoque estiver zerado, bloqueia antes de chamar lerInteiro
    if (produtos[idx].qtd_estoque == 0){//impede a retirada quando o saldo atual ja e 0 
        printf("Operacao cancelada: este produto esta com estoque zerado.\n");
        pausar();
        return;
    }

    // Passar qtd_estoque como maximo impede retirar mais do que ha disponivel
    int qtd_baixa = lerInteiro("Quantidade a retirar: ", 1, produtos[idx].qtd_estoque);//le a qtd a ser retirada exigindo no minimo 1 e no maximo o saldo exato dsiponivel em estoque 
    produtos[idx].qtd_estoque -= qtd_baixa;//subtrai a qtd retirada do saldo atual em memoria
    salvarProdutos(produtos, total_produtos);//persiste imediatamente o novo estoque no arquivo      

    printf("\nBaixa registrada com sucesso!\n");
    printf("Novo saldo em estoque: %d unidades\n", produtos[idx].qtd_estoque);//exibe o novo saldo 

    // Alerta imediato caso a retirada tenha deixado o produto em nivel critico
    if (produtos[idx].qtd_estoque == 0){//se a retirada zerou completamente o saldo do item , exibe um alerta
        printf("ALERTA: O estoque deste produto agora esta ZERADO!\n");//
    } else if (produtos[idx].qtd_estoque <= produtos[idx].estoque_minimo) {//caso n tenha zerado, mas tenha ficado <= ao estoque minimo, exibe o aviso 
        printf("ALERTA: Estoque abaixo ou igual ao minimo (%d unidades)!\n",
               produtos[idx].estoque_minimo);
    }

    pausar();
}
//funcao para listar produtos com estoque baixo ou zerado
void listarEstoqueBaixo(produto *produtos, int total_produtos){//recebe o vetor produtos e o total de itens cadastrados 
    limpaTela();
    desenhaBorda();
    printf("  PRODUTOS COM ESTOQUE BAIXO OU ZERADO\n");
    desenhaBorda();

    if (total_produtos == 0) {//verifica se existem produtos no cadastro, se o vetor estiver vazio, informa o usuario 
        printf("Nenhum produto cadastrado no sistema.\n");
        pausar();
        return;
    }

    int encontrados = 0;//inicializa o contador 

    printf("===========================================================================\n");
    printf("%-6s | %-25s | %-15s | %-7s | %-7s | %-8s\n",//usa alinhamento à esquerda com largura fixa 
           "COD", "NOME", "CATEGORIA", "ATUAL", "MINIMO", "SITUACAO");
    printf("===========================================================================\n");

    for (int i = 0; i < total_produtos; i++) {//percorre todo o vetor de produtos cadastrados 
        if (produtos[i].qtd_estoque <= produtos[i].estoque_minimo) {//filtra apenas os produtos cujo saldo atual eh menor ou igual ao limite configurado 
            const char *situacao = (produtos[i].qtd_estoque == 0) ? "ZERADO" : "BAIXO";//utiliza o operador ternario ? para classificar o status do item, se o estoque for exatamente 0, aponta para zerado, caso contrario, aponta para baixo 

            printf("%-6d | %-25.25s | %-15.15s | %7d | %7d | %-8s\n",//imprime os dados do produto em uma linha alinhada com o cabecalho
                   produtos[i].codigo,
                   produtos[i].nome,
                   produtos[i].categoria,
                   produtos[i].qtd_estoque,
                   produtos[i].estoque_minimo,
                   situacao);
            encontrados++;//incremtna o total de produtos em alerta 
        }
    }

    printf("===========================================================================\n");

    if (encontrados == 0) {//exibe uma mensagem positiva caso nenhum item esteja em nivel critico
        printf("Tudo certo! Nenhum produto esta com estoque baixo ou zerado.\n");
    } else {//informa o total de produtos que precisam ser repostos 
        printf("Total de produtos precisando de reposicao: %d\n", encontrados);
    }

    pausar();
}

// SUBMENUS DE PRODUTOS 
void menuProdutos(produto **produtos, int *total_produtos, int *capacidade_produtos) {//recebe ponteiros para as variaveis de controle do vetor dinamico alocadas na main
    int opcao;
    do {
        limpaTela();//limpa to terminal a cada repeticao de laco 
        desenhaBorda();
        printf("      MENU DE PRODUTOS\n");
        desenhaBorda();
        printf("1. Cadastrar produto\n");
        printf("2. Listar produtos\n");
        printf("3. Buscar produto\n");
        printf("4. Alterar cadastro\n");
        printf("5. Excluir produto\n");
        printf("0. Voltar\n");
        desenhaBorda();

        opcao = lerInteiro("Escolha uma opcao: ", 0, 5);
        //le e valida a esclha do usuario, garantindo que seja um numero dentre o intervalo permitido
        switch (opcao) {
            case 1: cadastrarProduto(produtos, total_produtos, capacidade_produtos); break;//repassa os tres ponteiros diretamente, pois o cadastro pode realocar o vetor, incremntar e dobrar
            case 2: listarProdutos(*produtos, *total_produtos); break;//acessa o conteúdo dos ponteiros com *, passando apenas o endereço base do vetor e o valor inteiro do total, já que a listagem apenas lê e ordena os itens existentes
            case 3: buscarProduto(*produtos, *total_produtos); break;//tambem passa os valores acessados, pois a busca realiza apenas consulta 
            case 4: alterarProduto(*produtos, *total_produtos); break;//passa o ponteiro simples e o valor inteiro 
            case 5: excluirProduto(*produtos, total_produtos); break;//passa ponteiro simples e o total 
            case 0: break;
        }
    } while (opcao != 0);
}
//SUBMENUS DE ESTOQUE 
void menuEstoque(produto *produtos, int total_produtos) {//recebe apenas um ponteiro simples para o vetor e o inteiro, n ha inclusao nem exclusao 
    int opcao;
    do {
        limpaTela();
        desenhaBorda();
        printf("      MENU DE ESTOQUE\n");
        desenhaBorda();
        printf("1. Entrada de mercadoria\n");
        printf("2. Baixa/retirada de estoque\n");
        printf("3. Produtos com estoque baixo ou zerado\n");
        printf("0. Voltar\n");
        desenhaBorda();

        opcao = lerInteiro("Escolha uma opcao: ", 0, 3);

        switch (opcao) {
            case 1: entradaEstoque(produtos, total_produtos); break;//chama a funcao que soma novas unidades ao saldo de um produto e salva no arquivo
            case 2: baixaEstoque(produtos, total_produtos); break;//funcao q registra retiradas manuais do estoque, bloqueando saldo negativo e alertando caso atinja o minimo 
            case 3: listarEstoqueBaixo(produtos, total_produtos); break;//chama a funcao que exibe a tabela dos itens com estoque zerado ou abaixo do limite minimo 
            case 0: break;
        }
    } while (opcao != 0);
}

// FUNCOES DE VENDAS
//ARMAZENAMENTO DE VENDAS
//grava todas as vendas que estão na memoria no arquivo "vendas.txt", para que não se percam quando o pragrama fechar. 
//escreve em um aquivo temporario e, se tudo certo troca o temporario pelo definitivo.
int salvarVendas(const venda *vendas, int total_vendas) { //retorno: 1 se salvo, 0 se falhou.
    FILE *f = fopen(ARQ_TEMP, "w"); //abre o arquivo temporario para escrita (apaga o conteudo antigo dele)
    if (f == NULL) {                //fopen devolve null quando nao consegue abrir
        printf("Aviso: nao foi possivel salvar as vendas.\n"); 
        return 0;                   //avisa e sai informando falha
    }

    fprintf(f, "%d\n", total_vendas);         //1a linha do arquivo: quantas vendas existem
    for (int i = 0; i < total_vendas; i++) {  //repete para cada venda do vetor
        const venda *v = &vendas[i];          //v aponta para venda i 
        //linha 1 da venda: codigo, data (time_t convertido para long long), quantidade de itens e status
        fprintf(f, "%d %lld %d %d\n", v->codigo, (long long)v->data, v->contador_itens, v->status);
        //linha 2 da venda: quatro valores decimais com 6 casas para não perder precisão
        fprintf(f, "%.6f %.6f %.6f %.6f\n", v->desconto, v->valor_total, v->valor_pago, v->troco);
        
        for (int j = 0; j < v->contador_itens; j++) {  //so os itens realmente usados (não as 100 posições)
            const item_venda *it = &v->itens[j];       //it aponta para o item j dessa venda
            //cada item ocupa 3 linhas: numeros / nome / categoria
            fprintf(f, "%d %d %.6f %.6f\n%s\n%s\n",
                    it->codigo_produto, it->quantidade, it->preco_unitario, it->preco_custo,
                    it->nome, it->categoria);
        }
    }
    
    //fclose descarrega o que faltava gravar e devolve diferente de 0 se deu erro.
    //so se fechou bem, substituirArquivo troca o temporario pelo vendas.txt definitivo.
    if (fclose(f) != 0 || !substituirArquivo(ARQ_TEMP, ARQ_VENDAS)) {
        printf("Aviso: falha ao gravar o arquivo de vendas.\n");
        return 0;
    }
    return 1;
}

//faz o caminho inverso do salvarVendas: le do arquivo as linhas de uma venda e preenche uma struct venda na memoria
//return: 1 se leu venda completa, 0 se faltou algo ou formato errado
int lerVendaDoArquivo(FILE *f, venda *v) { //f: arquivo ja aberto para leitura. v: endereço da venda que sera preenchida
    char linha[256];               //guarda cada linha lida do arquivo, como texto
    long long data;                //auxiliar: sscanf le long long, mas o campo v->data e time_t;
    memset(v, 0, sizeof(venda));   //zera a struct inteira para não sobrar lixo de memoria
    
    //le a linha 1 da venda e separa 4 numeros. se nao conseguiu ler extamente 4, o arquivo esta errado.
    if (!lerLinhaArquivo(f, linha, sizeof(linha)) ||
        sscanf(linha, "%d %lld %d %d", &v->codigo, &data, &v->contador_itens, &v->status) != 4) return 0;
    v->data = (time_t)data;  //converte o numero lido para time_t
    
    //proteção: um contador absurdo faria o laço dos intes estourar o vetor itens[MAX_ITENS]
    if (v->contador_itens < 0 || v->contador_itens > MAX_ITENS) return 0;

    //le a linha 2 da venda: quatro decimais
    if (!lerLinhaArquivo(f, linha, sizeof(linha)) ||
        sscanf(linha, "%lf %lf %lf %lf", &v->desconto, &v->valor_total,
               &v->valor_pago, &v->troco) != 4) return 0;

    for (int i = 0; i < v->contador_itens; i++) {  //repete para cada item da venda
        item_venda *it = &v->itens[i];             //it aponta para posição i do vetor de itens
        //linha numerica do item: codigo, quatidades, preco unitario preco custo
        if (!lerLinhaArquivo(f, linha, sizeof(linha)) ||
            sscanf(linha, "%d %d %lf %lf", &it->codigo_produto, &it->quantidade,
                   &it->preco_unitario, &it->preco_custo) != 4) return 0;
        if (!lerLinhaArquivo(f, linha, sizeof(linha))) return 0; //linha do nome
        snprintf(it->nome, TAM_NOME, "%s", linha);               //copia cortado se passar do tamanho
        if (!lerLinhaArquivo(f, linha, sizeof(linha))) return 0; //linha categoria
        snprintf(it->categoria, TAM_CATEGORIA, "%s", linha);
    }
    return 1;  //leu a venda inteira sem problemas
}

/*chamada uma vez, ao iniciar o programa. abre vendas.txt e usa lerVendaDoArquivo em repetição para trazer todas
as vendas para a memoria. tambem decide o que fazer se o arquivo estiver com problema
return: 1 se tudo certo, 0 se houve problema*/ 
int carregarVendas(venda **vendas, int *total_vendas, int *capacidade_vendas) {
    FILE *f = fopen(ARQ_VENDAS, "r");  //abre para leitura 
    if (f == NULL) {                   //arquivo não existe = primeira execução
        return 1;                      //não é erro começa com 0 vendas
    }

    char linha[256];                   //guarda a linha lida
    int qtd;                           //quantidade de vendas que o arquivo diz ter
    //a 1a linha do arquivo e a quantidade de vendas; confere se é um numero invalido
    if (!lerLinhaArquivo(f, linha, sizeof(linha)) || sscanf(linha, "%d", &qtd) != 1 || qtd < 0) {
        printf("Aviso: arquivo de vendas invalido. Iniciando sem vendas.\n");
        fclose(f);                               //fecha antes de renomear
        preservarArquivoCorrompido(ARQ_VENDAS);  //renomeia para .corrompido, para o proximo salvamento não apagar o original
        return 0;
    }
    
    //o vetor começou com espaço para CAPACIDADE_INICIAL vendas; se o arquivo tem mais, aumenta
    if (qtd > *capacidade_vendas) {
        venda *temp = realloc(*vendas, qtd * sizeof(venda));  //usa temp para não perder o vetor se o realloc falhar
        if (temp == NULL) {
            printf("Erro: memoria insuficiente para carregar as vendas.\n");
            fclose(f);
            return 0;
        }
        *vendas = temp;              //atualiza o ponteiro original com o novo endereço
        *capacidade_vendas = qtd;    //atualiza a capacidade
    }

    int lidas = 0; //quantas vendas foram lidas com sucesso ate agora
    //le uma venda por vez ate completar qtd ou ate alguma falhar
    while (lidas < qtd && lerVendaDoArquivo(f, &(*vendas)[lidas])) {
        lidas++;
    }
    fclose(f); //terminou de ler: fecha o arquivo

       if (lidas != qtd) { //leu menos que o arquivo prometia: esta imcompleto
        printf("Aviso: arquivo de vendas incompleto (%d de %d lidas).\n", lidas, qtd);
        preservarArquivoCorrompido(ARQ_VENDAS); 
        *total_vendas = 0; //não usa dados quebrados
        return 0;
    }
    if (!validarVendasCarregadas(*vendas, qtd)) { //confere status, desconto, codigos repetidos etc
        printf("Aviso: arquivo de vendas com dados invalidos.\n");
        preservarArquivoCorrompido(ARQ_VENDAS);
        *total_vendas = 0;
        return 0;
    }
    *total_vendas = qtd; //tudo certo: libera as vendas para o sistema usar
    return 1;
}
//descobre qual codigo dar para a proxima venda: o maior codigo existente + 1
int proximoCodigoVenda(venda *vendas, int total_vendas) {
    int maior = 0; //começa em 0: se não ha vendas, o proximo sera 1
    for (int i = 0; i < total_vendas; i++) { //percorre todas as vendas
        if (vendas[i].codigo > maior) { //achou um codigo maior que o maior ate agora?
            maior = vendas[i].codigo; //guarda como novo maior
        }
    }
    return maior + 1; //proximo codigo livre
}

// procura uma venda pelo codigo e devolve a posição dela no vetor. se não achar, devolve -1
int buscarIndiceVendaPorCodigo(venda *vendas, int total_vendas, int codigo) { 
    for (int i = 0; i < total_vendas; i++) { //olha uma por uma
        if (vendas[i].codigo == codigo) { //codigo bate?
            return i; // devolve a posição e encerra a função
        }
    }
    return -1; // percorreu tudo e não achou nada
}

// Arredonda para 2 casas decimais (evita erros de ponto flutuante no troco)
double arredondarCentavos(double valor) {
    return (long long)(valor * 100.0 + 0.5) / 100.0; // x100, +0.5 arredonda, (long long) corta os decimais, /100 volta para reais
}

// Soma quantidade * preco de todos os itens (antes do desconto)
double calcularSubtotal(const venda *v) {
    double subtotal = 0.0; //acumulador, começa zerado
    for (int i = 0; i < v->contador_itens; i++) { // para cada item da venda
        subtotal += v->itens[i].quantidade * v->itens[i].preco_unitario;
    }
    return subtotal; //total bruto
}
// Imprime a nota fiscal em qualquer saida (stdout ou arquivo)
void imprimirNotaFiscal(FILE *saida, const venda *v) {
    char data[TAM_DATA]; //texto "DD/MM/AAAA"
    char hora[6]; //texto "HH:MM" (5 caracteres + '\0')
    formatarData(v->data, data); //convete time_t para "DD/MM/AAAA"
    struct tm *info = localtime(&v->data); //separa p time_t em dia, mes, hora, minuto...
    strftime(hora, sizeof(hora), "%H:%M", info); //monta o texto da hora

    double subtotal = calcularSubtotal(v); //total bruto, antes do desconto

    fprintf(saida, "==================================================================\n");
    fprintf(saida, "                    NOTA FISCAL SIMPLIFICADA\n");
    fprintf(saida, "==================================================================\n");
    fprintf(saida, "Venda no: %d        Data: %s %s\n", v->codigo, data, hora);
    fprintf(saida, "Status: %s\n", v->status == VENDA_CONCLUIDA ? "CONCLUIDA" : "CANCELADA");
    fprintf(saida, "==================================================================\n");
    fprintf(saida, "%-5s | %-24s | %5s | %10s | %10s\n", "COD", "PRODUTO", "QTD", "UNIT (R$)", "TOTAL (R$)");
    fprintf(saida, "==================================================================\n");

    for (int i = 0; i < v->contador_itens; i++) { //uma linha da tabela por intem
        const item_venda *it = &v->itens[i];
        fprintf(saida, "%-5d | %-24.24s | %5d | %10.2f | %10.2f\n",
                it->codigo_produto, it->nome, it->quantidade,
                it->preco_unitario, it->quantidade * it->preco_unitario);
    }

    fprintf(saida, "==================================================================\n");
    fprintf(saida, "Subtotal:        R$ %10.2f\n", subtotal);
    fprintf(saida, "Desconto (%.2f%%): R$ %10.2f\n", v->desconto, arredondarCentavos(subtotal - v->valor_total));
    fprintf(saida, "TOTAL:           R$ %10.2f\n", v->valor_total);
    fprintf(saida, "Valor pago:      R$ %10.2f\n", v->valor_pago);
    fprintf(saida, "Troco:           R$ %10.2f\n", v->troco);
    fprintf(saida, "==================================================================\n");
}

/* grava a nota fiscal de uma venda num arquivo proprio, chamado nota_venda_<codigo>.txt,
reaproveita imprimirNotaFiscal, passando o arquivo no lugar da tela*/
void salvarNotaFiscal(const venda *v) {
    char nome_arquivo[64]; //guarda o nome montado
    // snprintf monta um texto; aqui, "nota_venda_" + codigo + ".txt"
    snprintf(nome_arquivo, sizeof(nome_arquivo), "nota_venda_%d.txt", v->codigo);

    FILE *f = fopen(nome_arquivo, "w"); //abre (ou cria) o arquivo para escrita 
    if (f == NULL) { //não consegui abrir 
        printf("Aviso: nao foi possivel salvar a nota fiscal em arquivo.\n");
        return;
    }
    imprimirNotaFiscal(f, v); //escreve a nota no arquivo em vez de na tela
    fclose(f); //fecha arquivo
    printf("Nota fiscal salva em \"%s\".\n", nome_arquivo);
}

/* REGISTRAR VENDA
1.monta o carinho (produto + quantidade, quantas vezes quiser); 2.pergunta o desconto e calcula o total; 
3.pergunta o valor pago e calcula troco; 4.pede confirmação; 5.confere estoque de novo; 6.da baixa no estoque,
guarda venda, salva arquivos e imprime nota*/
void registrarVenda(venda **vendas, int *total_vendas, int *capacidade_vendas,
                    produto *produtos, int total_produtos) {
    limpaTela();
    desenhaBorda();
    printf("       REGISTRAR VENDA\n");
    desenhaBorda();

    if (total_produtos == 0) {  // sem produto não ha o que vender
        printf("Nenhum produto cadastrado no sistema.\n");
        pausar();
        return;
    }

    // Garante espaco no vetor de vendas (dobra a capacidade se estiver cheio)
    if (*total_vendas == *capacidade_vendas) {
        int nova_capacidade = (*capacidade_vendas) * 2; // dobra a capacidade do vetor de vendas
        venda *temp = realloc(*vendas, nova_capacidade * sizeof(venda)); // temp protege contra falha do realloc
        if (temp == NULL) {
            printf("Erro: memoria insuficiente para registrar novas vendas.\n");
            pausar();
            return;
        }
        *vendas = temp; //atualiza o ponteiro original
        *capacidade_vendas = nova_capacidade;
    }

    venda nova; //venda temporaria, ainda nao esta no historico
    memset(&nova, 0, sizeof(venda)); // zera todos os campos 
    nova.codigo = proximoCodigoVenda(*vendas, *total_vendas); //define o codigo desta venda
    nova.contador_itens = 0; //carrinho comeca vazio

    printf("Venda no %d\n", nova.codigo);

    // 1. Monta o carrinho (o estoque so e alterado na confirmacao)
    while (1) { //repete ate o operadordigitar 0
        int codigo = lerInteiro("\nCodigo do produto (0 para finalizar itens): ", 0, INT_MAX); // 0 encerra o carrinho; INT_MAX = sem limite maximo
        if (codigo == 0) { // 0 = terminou de adicionar itens
            break; // sai do while
        }

        int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, codigo);
        if (idx == -1) { //codigo inexistente
            printf("Produto com codigo %d nao encontrado.\n", codigo);
            continue; //volta ao inicio do while
        }

        // Verifica se o produto ja esta no carrinho (para somar em vez de duplicar)
        int pos_item = -1;  // -1 = ainda não esta no carrinho
        for (int i = 0; i < nova.contador_itens; i++) {
            if (nova.itens[i].codigo_produto == codigo) {
                pos_item = i; //guarda a posição em que ele ja esta
                break;
            }
        }

        //quando ja foi colocado no carrinho deste produto (0 se ainda não esta)
        int no_carrinho = (pos_item == -1) ? 0 : nova.itens[pos_item].quantidade;
        //disponivel = estoque real - o que ja esta reservado no carrinho
        int disponivel = produtos[idx].qtd_estoque - no_carrinho;

        printf("Produto: %s | Preco: R$ %.2f | Disponivel: %d\n",
               produtos[idx].nome, produtos[idx].preco_venda, disponivel);

        if (disponivel <= 0) { //nao ha mais unidades para este produto
            printf("Sem estoque disponivel para este produto.\n");
            continue;
        }
        //produto novo no carrinho ja lotado (100 itens diferentes)
        if (pos_item == -1 && nova.contador_itens >= MAX_ITENS) {
            printf("Limite de %d itens diferentes por venda atingido.\n", MAX_ITENS);
            continue;
        }

        // o maximo aceito e "disponivel": impede vender mais do que existe
        int qtd = lerInteiro("Quantidade: ", 1, disponivel);

        if (pos_item == -1) {  //produto novo: cria uma linha no carrinho
            pos_item = nova.contador_itens; // a nova linha vai na primeira posição livre
            nova.contador_itens++; // agora o carrinho tem um item a mais
            nova.itens[pos_item].codigo_produto = codigo;
            nova.itens[pos_item].quantidade = qtd;
            //copia os preços e textos do produto: o historico fica escreverRelatorioFaturamento
            //mesmo que o produto muede de preço ou seja excluido depois
            nova.itens[pos_item].preco_unitario = produtos[idx].preco_venda;
            nova.itens[pos_item].preco_custo = produtos[idx].preco_custo;
            snprintf(nova.itens[pos_item].nome, TAM_NOME, "%s", produtos[idx].nome); // copia o nome: a venda guarda uma FOTO do produto
            snprintf(nova.itens[pos_item].categoria, TAM_CATEGORIA, "%s", produtos[idx].categoria);
        } else { //produto ja estava: so soma quantidade
            nova.itens[pos_item].quantidade += qtd;
        }

        printf("Adicionado: %d x %s = R$ %.2f\n", qtd, produtos[idx].nome,
               qtd * produtos[idx].preco_venda);
    }

    if (nova.contador_itens == 0) { //saiu sem adicionar nada
        printf("\nNenhum item informado. Venda descartada.\n");
        pausar();
        return;
    }

    // 2. Desconto e total
    double subtotal = calcularSubtotal(&nova); //total bruto
    printf("\nSubtotal: R$ %.2f\n", subtotal);
    nova.desconto = lerDecimal("Desconto em % (0 a 100): ", 0.0, 100.0);
    nova.valor_total = arredondarCentavos(subtotal * (1.0 - nova.desconto / 100.0));
    printf("TOTAL A PAGAR: R$ %.2f\n", nova.valor_total);

    // 3. Pagamento e troco
    //o minimo aceito e o proprio total: não deixa pagar a menos
    nova.valor_pago = lerDecimal("Valor pago pelo cliente (R$): ", nova.valor_total, LIMITE_VALOR_PAGO);
    nova.troco = arredondarCentavos(nova.valor_pago - nova.valor_total);
    printf("Troco: R$ %.2f\n", nova.troco);

    // 4. Confirmacao
    int confirma = lerInteiro("\nConfirmar venda? (1 - Sim / 2 - Nao): ", 1, 2);
    if (confirma == 2) {
        printf("\nVenda descartada. O estoque nao foi alterado.\n");
        pausar();
        return; // "nova" some, nada foi gravado
    }

    // 5. Ultima verificação do estoque, antes de mexer em qualquer coisa
    for (int i = 0; i < nova.contador_itens; i++) {
        int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, nova.itens[i].codigo_produto);
        if (idx == -1 || produtos[idx].qtd_estoque < nova.itens[i].quantidade) {
            printf("\nErro: estoque insuficiente para \"%s\". Venda nao realizada.\n", nova.itens[i].nome);
            pausar();
            return;
        }
    }

    // 6. Da baixa no estoque, finaliza e guarda no historico
    
    //6a. da baixa no estoque de cada item
    for (int i = 0; i < nova.contador_itens; i++) {
        int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, nova.itens[i].codigo_produto);
        produtos[idx].qtd_estoque -= nova.itens[i].quantidade;
    }

    nova.data = time(NULL); //data e hora de agora
    nova.status = VENDA_CONCLUIDA; //marca como concluida

    (*vendas)[*total_vendas] = nova; //copia a venda para a proxima posiçõa livre do historico
    (*total_vendas)++; //agora existe uma venda a mais 
    salvarVendas(*vendas, *total_vendas); //grava o historico no arquivo
    salvarProdutos(produtos, total_produtos); //grava o estoque atualizado

    printf("\nVenda registrada com sucesso!\n\n");
    imprimirNotaFiscal(stdout, &nova); //mostra a nota na tela 
    salvarNotaFiscal(&nova); // e grava a nota em arquivo

    // Alertas para os produtos que acabaram de ser vendidos 
    for (int i = 0; i < nova.contador_itens; i++) {
        int idx = buscarIndiceProdutoPorCodigo(produtos, total_produtos, nova.itens[i].codigo_produto);
        if (produtos[idx].qtd_estoque == 0) {
            printf("ALERTA: \"%s\" ficou com estoque ZERADO!\n", produtos[idx].nome);
        } else if (produtos[idx].qtd_estoque <= produtos[idx].estoque_minimo) {
            printf("ALERTA: \"%s\" ficou com estoque baixo (%d un., minimo %d).\n",
                   produtos[idx].nome, produtos[idx].qtd_estoque, produtos[idx].estoque_minimo);
        }
    }

    pausar();
}

// imprime o titulo das colunas da tabela de vendas. exite separada porque é usada em dois lugares (listarVendas e consultarVenda por data)
void imprimirCabecalhoVendas() {
    printf("=======================================================================\n");
    printf("%-6s | %-16s | %-6s | %-9s | %-12s | %-10s\n",
           "COD", "DATA/HORA", "ITENS", "DESCONTO", "TOTAL (R$)", "STATUS");
    printf("=======================================================================\n");
}

//imprime uma linha da tabela de vendas (resumo de uma venda). usada em listarVendas e consultarVenda por data.
void imprimirLinhaVenda(const venda *v) {
    char data[TAM_DATA]; // "DD/MM/AAAA"
    char hora[6]; //"HH:MM"
    formatarData(v->data, data);// preenche a data
    struct tm *info = localtime(&v->data); //separa o time_t em campos
    strftime(hora, sizeof(hora), "%H:%M", info); // preenche a hora

    char data_hora[20]; // vai juntar data + hora
    snprintf(data_hora, sizeof(data_hora), "%s %s", data, hora);

    // %8.2f%% imprime o desconto com 2 casas seguido do simbolo %
    printf("%-6d | %-16s | %-6d | %8.2f%% | %12.2f | %-10s\n",
           v->codigo, data_hora, v->contador_itens, v->desconto, v->valor_total,
           v->status == VENDA_CONCLUIDA ? "CONCLUIDA" : "CANCELADA");
}

//mostra o historico completo de vendas: uma linha por vez, concluidas e canceladas
void listarVendas(venda *vendas, int total_vendas) {
    limpaTela();
    desenhaBorda();
    printf("     HISTORICO DE VENDAS\n");
    desenhaBorda();

    if (total_vendas == 0) { // historico vazio
        printf("Nenhuma venda registrada.\n");
        pausar();
        return;
    }

    imprimirCabecalhoVendas(); //titulo das colunas
    for (int i = 0; i < total_vendas; i++) { //uma linha para cada venda
        imprimirLinhaVenda(&vendas[i]); // &vendas[i] = endereço da venda i
    }
    printf("=======================================================================\n");
    printf("Total de vendas: %d\n", total_vendas);
    pausar();
}

//devolve quantos dias tem um mes, considerando ano bissexto em fevereiro
int diasNoMes(int mes, int ano) {
    int dias[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int bissexto = (ano % 4 == 0 && ano % 100 != 0) || (ano % 400 == 0);
    if (mes == 2 && bissexto) {
        return 29;
    }
    return dias[mes - 1];  //mes-1 porque o vetor começa em 0
}

// Le uma data DD/MM/AAAA valida e devolve normalizada em destino (tamanho TAM_DATA).
// Retorna 1 se leu, 0 se a entrada acabou.
int lerData(const char *mensagem, char destino[]) {
    char texto[TAM_NOME]; //texto digitado pelo usuario 
    int d, m, a; //dia, mes e ano extraidos do texto
    char extra; //detecta lixo digitado depois da data 

    while (1) { //repete ate dar certo (o return sai do laço)
        if (!lerTexto(mensagem, texto, TAM_NOME)) {  //entrada encerrada (fim de arquivo)
            return 0;
        }
        //sscanf tenta ler "numero/numero/numero" e, opcionalmente, um caractere extra
        //se devolver exatamente 3, so os 3 numeros foram lido (nada sobrando depois)
        //depois confere se ano, mes e dia estao em faixas possiveis
        if (sscanf(texto, "%d/%d/%d %c", &d, &m, &a, &extra) == 3 &&
            a >= 1900 && a <= 9999 && m >= 1 && m <= 12 &&
            d >= 1 && d <= diasNoMes(m, a)) {
            // %02d completa com zero a esquerda: 5 vira "05"
            snprintf(destino, TAM_DATA, "%02d/%02d/%04d", d, m, a);
            return 1;
        }
        printf("Erro: data invalida. Use o formato DD/MM/AAAA.\n");
    }
}
/*permite buscar vendas de dois jeitos
-por codigo: mostra a nota fiscal completa daquela venda
-por data: lista (em tabela) todas as vendas daquele dia*/
void consultarVenda(venda *vendas, int total_vendas) {
    limpaTela();
    desenhaBorda();
    printf("     CONSULTAR VENDA\n");
    desenhaBorda();

    if (total_vendas == 0) {
        printf("Nenhuma venda registrada.\n");
        pausar();
        return;
    }

    printf("1. Consultar por codigo\n");
    printf("2. Consultar por data\n");
    printf("0. Voltar\n");
    desenhaBorda();

    int opcao = lerInteiro("Escolha o tipo de consulta: ", 0, 2);
    if (opcao == 0) return; //voltar ao menu

    if (opcao == 1) {  //consulta por codigo 
        int codigo = lerInteiro("Digite o codigo da venda: ", 1, INT_MAX);
        int idx = buscarIndiceVendaPorCodigo(vendas, total_vendas, codigo);

        if (idx == -1) {  //não achou
            printf("\nVenda %d nao encontrada.\n", codigo);
        } else {
            printf("\n");
            imprimirNotaFiscal(stdout, &vendas[idx]);  //mostra a nota completa na tela
        }
    } else {  //consulta por data
        char data_busca[TAM_DATA]; //data que o usuario digitou
        if (!lerData("Digite a data (DD/MM/AAAA): ", data_busca)) {
            return; // entrada encerrada
        }

        int encontradas = 0; //conta quantas vendas batem
        char data_venda[TAM_DATA]; //data de cada venda, como texto

        printf("\nVendas do dia %s:\n", data_busca);
        for (int i = 0; i < total_vendas; i++) {
            formatarData(vendas[i].data, data_venda); //converte a data da venda para texto
            if (strcmp(data_venda, data_busca) == 0) { //strcmp devolve 0 quando os textos são iguais
                if (encontradas == 0) {
                    imprimirCabecalhoVendas(); // imprime o titulo so antes da primeira venda achada
                }
                imprimirLinhaVenda(&vendas[i]);
                encontradas++;
            }
        }

        if (encontradas == 0) {
            printf("Nenhuma venda encontrada nessa data.\n");
        } else {
            printf("=======================================================================\n");
            printf("Total encontrado: %d venda(s).\n", encontradas);
            printf("Use a consulta por codigo para ver a nota completa.\n");
        }
    }

    pausar();
}

//cancela uma venda ja concluida e devolve os itens ao estoque
//a venda não é apagada: só muda o status para cancelada, e continua no historico (imortante para controle e relatorios)
void cancelarVenda(venda *vendas, int total_vendas, produto *produtos, int total_produtos) {
    limpaTela();
    desenhaBorda();
    printf("       CANCELAR VENDA\n");
    desenhaBorda();

    if (total_vendas == 0) {
        printf("Nenhuma venda registrada.\n");
        pausar();
        return;
    }

    int codigo = lerInteiro("Digite o codigo da venda a cancelar: ", 1, INT_MAX);
    int idx = buscarIndiceVendaPorCodigo(vendas, total_vendas, codigo);

    if (idx == -1) {  //venda não existe
        printf("\nVenda %d nao encontrada.\n", codigo);
        pausar();
        return;
    }

    if (vendas[idx].status == VENDA_CANCELADA) {  //evita devolver ao estoque duas vezes
        printf("\nEsta venda ja foi cancelada anteriormente.\n");
        pausar();
        return;
    }

    printf("\n");
    imprimirNotaFiscal(stdout, &vendas[idx]); //mostra a venda para o operador conferir

    int confirma = lerInteiro("Tem certeza que deseja cancelar esta venda? (1 - Sim / 2 - Nao): ", 1, 2);
    if (confirma == 2) {
        printf("\nCancelamento abortado.\n");
        pausar();
        return;
    }

    // Devolve cada item ao estoque
    for (int i = 0; i < vendas[idx].contador_itens; i++) {
        item_venda *it = &vendas[idx].itens[i]; //item atual 
        //procura o produto no cadastro atual, pelo codigo guardado no item 
        int p = buscarIndiceProdutoPorCodigo(produtos, total_produtos, it->codigo_produto);

        if (p == -1) {
            // o produto foi excluido do cadastro: não ha para onde devolver, so avisa
            printf("Aviso: \"%s\" (cod. %d) foi excluido do cadastro; %d un. nao puderam ser devolvidas.\n",
                   it->nome, it->codigo_produto, it->quantidade);
        } else if (INT_MAX - produtos[p].qtd_estoque < it->quantidade) {
            //somar estouraria o maior int possivel; testa por subtração para não estourar no proprio teste
            printf("Aviso: devolver %d un. de \"%s\" estouraria o limite do estoque; item nao devolvido.\n",
                   it->quantidade, it->nome);
        } else {
            produtos[p].qtd_estoque += it->quantidade; // caso normal: devolve ao estoque
        }
    }

    vendas[idx].status = VENDA_CANCELADA; // marca como cancela (não apaga a venda)
    salvarVendas(vendas, total_vendas);//grava a mudança de status
    salvarProdutos(produtos, total_produtos);// grava o estoque devolvido
    printf("\nVenda cancelada e estoque atualizado!\n");
    pausar();
}

/*menu vendas: mostra o submenu de vendas e chama a função escolhida. repete ate o usuario escolher 0. recebe ponteiros de
duplo nivel (**) para repassar ao registrarVenda, que pode precisar aumento o vetor*/
void menuVendas(venda **vendas, int *total_vendas, int *capacidade_vendas,
                produto *produtos, int total_produtos) {
    int opcao; //opção escolhida no menu 
    do {       //do...while: executa ao menos uma vez
        limpaTela();
        desenhaBorda();
        printf("       MENU DE VENDAS\n");
        desenhaBorda();
        printf("1. Registrar venda\n");
        printf("2. Listar todas as vendas\n");
        printf("3. Consultar venda (codigo ou data)\n");
        printf("4. Cancelar venda\n");
        printf("0. Voltar\n");
        desenhaBorda();

        opcao = lerInteiro("Escolha uma opcao: ", 0, 4);  // so aceita de 0 a 4

        switch (opcao) {
            case 1: registrarVenda(vendas, total_vendas, capacidade_vendas, produtos, total_produtos); break;
            case 2: listarVendas(*vendas, *total_vendas); break;
            case 3: consultarVenda(*vendas, *total_vendas); break;
            case 4: cancelarVenda(*vendas, *total_vendas, produtos, total_produtos); break;
            case 0: break;
        }
    } while (opcao != 0);
}

// --- INICIO - RELATORIOS ---

// Nomes dos arquivos de relatorio (sobrescritos a cada geracao)
#define ARQ_REL_ESTOQUE "relatorio_estoque.txt"          // relatorio 1
#define ARQ_REL_ESTOQUE_BAIXO "relatorio_estoque_baixo.txt" // relatorio 2
#define ARQ_REL_RANKING "relatorio_ranking.txt"          // relatorio 3
#define ARQ_REL_FATURAMENTO "relatorio_faturamento.txt"  // relatorio 4
#define ARQ_REL_LUCRO "relatorio_lucro.txt"              // relatorio 5
#define ARQ_REL_CATEGORIA "relatorio_categoria_dia.txt"  // relatorio 6

// Uma linha do ranking de mais vendidos (soma das quantidades de um produto)
typedef struct item_ranking{
    int codigo;          // codigo do produto
    char nome[TAM_NOME]; // nome do produto (copiado do item da venda)
    long long quantidade;// total de unidades vendidas (long long evita estouro do int)
}item_ranking;

// Uma linha da tabela "categoria x dia da semana"
typedef struct linha_categoria{
    char categoria[TAM_CATEGORIA]; // nome da categoria
    long long por_dia[7];          // unidades vendidas por dia (0 = domingo ... 6 = sabado)
    long long total;               // total de unidades da categoria
}linha_categoria;

// FUNCOES AUXILIARES DOS RELATORIOS
// Cada relatorio é escrito por uma função que recebe um FILE *saida.
// Chamando-a com stdout ele aparece na tela; chamando-a com um arquivo ele é salvo.

// Desenha uma linha de '=' (na tela ou no arquivo) com a largura informada
void desenhaLinhaRelatorio(FILE *saida, int largura) {
    for (int i = 0; i < largura; i++) {
        fputc('=', saida); // escreve um caractere '=' por vez
    }
    fputc('\n', saida);
}

// Escreve o cabecalho padrao: borda, titulo e data de geracao
void cabecalhoRelatorio(FILE *saida, const char *titulo) {
    char data[TAM_DATA]; // texto da data ("DD/MM/AAAA")
    formatarData(time(NULL), data); // time(NULL) = data/hora de agora
    desenhaLinhaRelatorio(saida, 27); // linha de "=" (tela ou arquivo)
    fprintf(saida, "  %s\n", titulo); // titulo do relatorio
    fprintf(saida, "  Gerado em: %s\n", data); // data de hoje
    desenhaLinhaRelatorio(saida, 27); // linha de "=" (tela ou arquivo)
}

// Abre o arquivo do relatorio para escrita; mostra erro e devolve NULL se falhar
FILE *abrirArquivoRelatorio(const char *nome_arquivo) {
    FILE *arq = fopen(nome_arquivo, "w"); // "w" = texto, apaga o conteudo anterior
    if (arq == NULL) { // nao conseguiu criar o arquivo?
        printf("\nErro: nao foi possivel criar o arquivo \"%s\".\n", nome_arquivo);
    }
    return arq; // devolve o arquivo aberto (ou NULL)
}

// Fecha o arquivo do relatorio e informa se foi salvo corretamente
void finalizarRelatorio(FILE *arq, const char *nome_arquivo) {
    int erro = ferror(arq); // houve erro em alguma escrita?
    if (fclose(arq) != 0 || erro) { // fechou com problema ou houve erro de escrita?
        printf("\nErro: falha ao gravar o arquivo \"%s\".\n", nome_arquivo);
    } else {
        printf("\nRelatorio salvo no arquivo: %s\n", nome_arquivo);
    }
}

// Quantos itens de uma venda sao validos (protege contra contador fora do limite)
int contarItensValidos(venda v) {
    if (v.contador_itens < 0) return 0; // contador negativo: trata como 0
    if (v.contador_itens > MAX_ITENS) return MAX_ITENS; // passou do limite: usa o limite
    return v.contador_itens; // contador normal
}

// Converte uma data "DD/MM/AAAA" (ja validada pela lerData) em time_t.
// fim_do_dia = 0 usa 00:00:00 (inicio do periodo); fim_do_dia = 1 usa 23:59:59.
// Retorna 1 se converteu e 0 se a data esta fora do intervalo que o sistema suporta.
int dataParaTimeT(const char *data, int fim_do_dia, time_t *destino) {
    int dia, mes, ano;
    if (sscanf(data, "%d/%d/%d", &dia, &mes, &ano) != 3) { // separa dia, mes e ano
        return 0;
    }

    struct tm info; // struct do C que guarda dia, mes, ano, hora...
    memset(&info, 0, sizeof(info)); // zera todos os campos da struct
    info.tm_mday = dia;
    info.tm_mon = mes - 1;     // tm_mon vai de 0 a 11
    info.tm_year = ano - 1900; // tm_year conta a partir de 1900
    info.tm_hour = fim_do_dia ? 23 : 0; // hora: 23 (fim do dia) ou 0 (inicio)
    info.tm_min = fim_do_dia ? 59 : 0; // minuto: 59 ou 0
    info.tm_sec = fim_do_dia ? 59 : 0; // segundo: 59 ou 0
    info.tm_isdst = -1;        // deixa o sistema decidir sobre horario de verao

    time_t t = mktime(&info);  // converte struct tm em time_t
    if (t == (time_t)-1) { // mktime falhou: data fora do intervalo
        printf("Erro: data fora do intervalo suportado pelo sistema.\n"); // avisa o usuario
        return 0;
    }

    *destino = t; // entrega o resultado ao chamador
    return 1;
}

// ============================================================================
// RELATORIO 1 - QUANTIDADE DE PRODUTOS E VALOR TOTAL EM ESTOQUE
// ============================================================================
void escreverRelatorioEstoque(FILE *saida, produto *produtos, int total_produtos) {
    long long total_unidades = 0;  // soma das unidades em estoque
    int com_estoque = 0;           // produtos com pelo menos 1 unidade
    double valor_custo = 0.0;      // estoque avaliado pelo preco de custo
    double valor_venda = 0.0;      // estoque avaliado pelo preco de venda

    for (int i = 0; i < total_produtos; i++) {
        if (produtos[i].qtd_estoque > 0) { // so conta produtos disponiveis
            com_estoque++; // conta o produto que tem ao menos 1 unidade
            total_unidades += produtos[i].qtd_estoque;
            valor_custo += produtos[i].qtd_estoque * produtos[i].preco_custo; // valor a preco de custo (qtd x custo)
            valor_venda += produtos[i].qtd_estoque * produtos[i].preco_venda; // valor a preco de venda (qtd x venda)
        }
    }

    cabecalhoRelatorio(saida, "RELATORIO DE ESTOQUE"); // titulo + data
    fprintf(saida, "Produtos cadastrados:             %d\n", total_produtos); // quantidade de produtos cadastrados
    fprintf(saida, "Produtos disponiveis em estoque:  %d\n", com_estoque); // quantos tem ao menos 1 unidade
    fprintf(saida, "Total de unidades em estoque:     %lld\n", total_unidades); // soma de todas as unidades
    fprintf(saida, "Valor do estoque (preco custo):   R$ %.2f\n", valor_custo); // valor total a custo (%.2f = 2 casas)
    fprintf(saida, "Valor do estoque (preco venda):   R$ %.2f\n", valor_venda); // valor total a preco de venda
    desenhaLinhaRelatorio(saida, 27); // linha de "=" (tela ou arquivo)
}

void relatorioEstoque(produto *produtos, int total_produtos) {
    limpaTela();
    escreverRelatorioEstoque(stdout, produtos, total_produtos); // mostra na tela

    FILE *arq = abrirArquivoRelatorio(ARQ_REL_ESTOQUE); // abre o .txt do relatorio
    if (arq != NULL) {
        escreverRelatorioEstoque(arq, produtos, total_produtos); // salva no arquivo
        finalizarRelatorio(arq, ARQ_REL_ESTOQUE); // fecha e avisa que salvou
    }
    pausar(); // espera o usuario apertar Enter
}

// ============================================================================
// RELATORIO 2 - PRODUTOS COM ESTOQUE BAIXO OU ZERADO
// ============================================================================
void escreverRelatorioEstoqueBaixo(FILE *saida, produto *produtos, int total_produtos) {
    cabecalhoRelatorio(saida, "ESTOQUE BAIXO OU ZERADO"); // titulo + data
    int encontrados = 0; // conta produtos que precisam de reposicao

    fprintf(saida, "===========================================================================\n");
    fprintf(saida, "%-6s | %-25s | %-15s | %-7s | %-7s | %-8s\n", // cabecalho da tabela (%-6s = texto alinhado a esquerda)
            "COD", "NOME", "CATEGORIA", "ATUAL", "MINIMO", "SITUACAO");
    fprintf(saida, "===========================================================================\n");

    for (int i = 0; i < total_produtos; i++) {
        if (produtos[i].qtd_estoque <= produtos[i].estoque_minimo) { // inferior ou igual ao minimo
            const char *situacao = (produtos[i].qtd_estoque == 0) ? "ZERADO" : "BAIXO"; // zero = ZERADO, senao BAIXO
            fprintf(saida, "%-6d | %-25.25s | %-15.15s | %7d | %7d | %-8s\n", // linha do produto (%.25s corta o texto em 25 letras)
                    produtos[i].codigo, produtos[i].nome, produtos[i].categoria,
                    produtos[i].qtd_estoque, produtos[i].estoque_minimo, situacao);
            encontrados++; // conta mais um

        }
    }

    fprintf(saida, "===========================================================================\n");
    if (encontrados == 0) { // nenhum encontrado?
        fprintf(saida, "Nenhum produto esta com estoque baixo ou zerado.\n");
    } else {
        fprintf(saida, "Total de produtos precisando de reposicao: %d\n", encontrados);
    }
}

void relatorioEstoqueBaixo(produto *produtos, int total_produtos) {
    limpaTela();
    escreverRelatorioEstoqueBaixo(stdout, produtos, total_produtos);

    FILE *arq = abrirArquivoRelatorio(ARQ_REL_ESTOQUE_BAIXO); // abre o .txt do relatorio
    if (arq != NULL) {
        escreverRelatorioEstoqueBaixo(arq, produtos, total_produtos);
        finalizarRelatorio(arq, ARQ_REL_ESTOQUE_BAIXO); // fecha e avisa que salvou
    }
    pausar(); // espera o usuario apertar Enter
}

// ============================================================================
// RELATORIO 3 - RANKING DOS PRODUTOS MAIS VENDIDOS (ORDEM DECRESCENTE)
// ============================================================================
// Soma as quantidades vendidas de cada produto (apenas vendas concluidas) e ordena.
// Usa os dados guardados nos itens da venda, entao funciona mesmo se o produto
// tiver sido excluido do cadastro depois. Retorna 0 se faltar memoria.
int montarRanking(venda *vendas, int total_vendas, item_ranking **ranking, int *total_ranking) {
    *ranking = NULL; // comeca sem ranking
    *total_ranking = 0; // comeca com zero linhas

    long long total_itens = 0; // maximo de linhas distintas possiveis
    for (int i = 0; i < total_vendas; i++) {
        if (vendas[i].status == VENDA_CONCLUIDA) { // so vendas concluidas contam
            total_itens += contarItensValidos(vendas[i]); // soma os itens (maximo de linhas distintas)
        }
    }
    if (total_itens == 0) { // nada vendido: ranking vazio
        return 1; // nada vendido ainda: ranking vazio (nao e erro)
    }

    item_ranking *lista = malloc((size_t)total_itens * sizeof(item_ranking)); // reserva memoria para o ranking
    if (lista == NULL) { // malloc falhou: sem memoria
        return 0; // sem memoria
    }
    int quantidade_lista = 0; // quantas linhas ja foram criadas

    for (int i = 0; i < total_vendas; i++) {
        if (vendas[i].status != VENDA_CONCLUIDA) continue; // cancelada nao conta

        for (int j = 0; j < contarItensValidos(vendas[i]); j++) { // para cada item da venda
            item_venda item = vendas[i].itens[j]; // copia o item atual

            int pos = -1; // procura o produto na lista
            for (int k = 0; k < quantidade_lista; k++) { // procura o produto na lista
                if (lista[k].codigo == item.codigo_produto) { // ja esta na lista?
                    pos = k; // guarda a posicao
                    break; // achou: para de procurar
                }
            }
            if (pos == -1) { // primeira vez que aparece: cria a linha
                pos = quantidade_lista; // cria a linha no fim da lista
                lista[pos].codigo = item.codigo_produto; // guarda o codigo
                snprintf(lista[pos].nome, TAM_NOME, "%s", item.nome); // guarda o nome
                lista[pos].quantidade = 0; // comeca com zero unidades
                quantidade_lista++; // agora a lista tem uma linha a mais
            }
            lista[pos].quantidade += item.quantidade; // soma as unidades vendidas
        }
    }

    // Selection Sort decrescente por quantidade (sem funcoes prontas de ordenacao)
    for (int i = 0; i < quantidade_lista - 1; i++) { // Selection Sort: para cada posicao...
        int indice_maior = i; //...assume que o maior esta aqui...
        for (int j = i + 1; j < quantidade_lista; j++) { // ...e compara com os seguintes
            if (lista[j].quantidade > lista[indice_maior].quantidade || // achou um maior?
                (lista[j].quantidade == lista[indice_maior].quantidade &&
                 lista[j].codigo < lista[indice_maior].codigo)) { // empate: menor codigo primeiro
                indice_maior = j; // guarda o novo maior
            }
        }
        if (indice_maior != i) { // precisa trocar?
            item_ranking temp = lista[i]; // troca (usa temp para nao perder um dos valores)
            lista[i] = lista[indice_maior];
            lista[indice_maior] = temp;
        }
    }

    *ranking = lista; // entrega a lista ao chamador
    *total_ranking = quantidade_lista; // entrega o tamanho
    return 1;
}

void escreverRelatorioRanking(FILE *saida, item_ranking *ranking, int total_ranking) {
    cabecalhoRelatorio(saida, "RANKING MAIS VENDIDOS"); // titulo + data


    if (total_ranking == 0) { // sem vendas
        fprintf(saida, "Nenhuma venda concluida registrada.\n");
        return;
    }

    fprintf(saida, "=====================================================\n"); 
    fprintf(saida, "%-4s | %-6s | %-25s | %-10s\n", "POS", "COD", "NOME", "QTD VENDIDA"); // cabecalho da tabela
    fprintf(saida, "=====================================================\n");
    for (int i = 0; i < total_ranking; i++) { // imprime do mais vendido ao menos
        fprintf(saida, "%-4d | %-6d | %-25.25s | %11lld\n", // linha: posicao, codigo, nome, quantidade (%lld = long long)
                i + 1, ranking[i].codigo, ranking[i].nome, ranking[i].quantidade);
    }
    fprintf(saida, "=====================================================\n");
}

void relatorioRanking(venda *vendas, int total_vendas) {
    limpaTela();
    item_ranking *ranking = NULL; // ponteiro que recebera o ranking
    int total_ranking = 0; // tamanho do ranking

    if (!montarRanking(vendas, total_vendas, &ranking, &total_ranking)) { // monta o ranking (0 = faltou memoria)
        printf("Erro: memoria insuficiente para gerar o ranking.\n");
        pausar(); // espera o usuario apertar Enter
        return;
    }

    escreverRelatorioRanking(stdout, ranking, total_ranking); // mostra na tela

    FILE *arq = abrirArquivoRelatorio(ARQ_REL_RANKING); // abre o .txt do relatorio
    if (arq != NULL) {
        escreverRelatorioRanking(arq, ranking, total_ranking); // salva no arquivo
        finalizarRelatorio(arq, ARQ_REL_RANKING); // fecha e avisa que salvou
    }

    free(ranking); // libera a memoria (free(NULL) e permitido)
    pausar(); // espera o usuario apertar Enter
}

// ============================================================================
// RELATORIO 4 - TOTAL DE VENDAS E FATURAMENTO POR DIA / PERIODO
// ============================================================================
void escreverRelatorioFaturamento(FILE *saida, venda *vendas, int total_vendas,
                                  time_t inicio, time_t fim) {
    char data_inicial[TAM_DATA], data_final[TAM_DATA], data_dia[TAM_DATA]; // textos das datas
    formatarData(inicio, data_inicial); // time_t -> "DD/MM/AAAA"
    formatarData(fim, data_final); // time_t -> "DD/MM/AAAA"

    cabecalhoRelatorio(saida, "FATURAMENTO POR PERIODO"); // titulo + data
    fprintf(saida, "Periodo: %s a %s\n", data_inicial, data_final); // mostra o periodo pedido
    fprintf(saida, "=====================================================\n");
    fprintf(saida, "%-12s | %-8s | %-14s\n", "DATA", "VENDAS", "FATURAMENTO"); // cabecalho da tabela
    fprintf(saida, "=====================================================\n");

    int total_concluidas = 0, total_canceladas = 0; // contadores do periodo
    double faturamento_total = 0.0; // soma do dinheiro das vendas concluidas

    // Percorre o periodo dia a dia, comecando em 00:00:00 do dia inicial
    struct tm dia_info = *localtime(&inicio); // copia a struct (localtime reaproveita o mesmo espaco)
    dia_info.tm_hour = 0; // volta para 00:00:00 do dia inicial
    dia_info.tm_min = 0;
    dia_info.tm_sec = 0;
    dia_info.tm_isdst = -1;
    time_t inicio_dia = mktime(&dia_info); // converte de volta para time_t

    while (inicio_dia != (time_t)-1 && inicio_dia <= fim) { // repete dia a dia ate passar da data final
        struct tm prox_info = dia_info; // copia para calcular o dia seguinte
        prox_info.tm_mday += 1;  // dia seguinte (mktime ajusta fim de mes/ano sozinho)
        prox_info.tm_isdst = -1;
        time_t prox_dia = mktime(&prox_info); // inicio do dia seguinte
        if (prox_dia == (time_t)-1) break; // protege contra erro de conversao

        int concluidas_dia = 0; // vendas concluidas deste dia
        double faturamento_dia = 0.0; // dinheiro deste dia

        for (int i = 0; i < total_vendas; i++) {
            if (vendas[i].data >= inicio_dia && vendas[i].data < prox_dia) { // venda caiu neste dia
                if (vendas[i].status == VENDA_CONCLUIDA) { // so vendas concluidas contam
                    concluidas_dia++; // conta a venda
                    faturamento_dia += vendas[i].valor_total; // soma o valor total (ja com desconto)
                } else {
                    total_canceladas++; // cancelada: so conta, nao soma dinheiro
                }
            }
        }

        if (concluidas_dia > 0) { // so imprime dias que tiveram venda
            formatarData(inicio_dia, data_dia); // data do dia atual
            fprintf(saida, "%-12s | %8d | R$ %11.2f\n", data_dia, concluidas_dia, faturamento_dia); // linha do dia
        }
        total_concluidas += concluidas_dia; // acumula no total do periodo
        faturamento_total += faturamento_dia; // acumula o faturamento

        dia_info = prox_info; // avanca para o proximo dia
        inicio_dia = prox_dia; // passa para o proximo dia
    }

    fprintf(saida, "=====================================================\n");
    if (total_concluidas == 0) { // nenhuma venda no periodo?
        fprintf(saida, "Nenhuma venda concluida no periodo.\n");
    }
    fprintf(saida, "Vendas concluidas:  %d\n", total_concluidas); // total de vendas realizadas
    fprintf(saida, "Vendas canceladas:  %d\n", total_canceladas); // quantas foram canceladas
    fprintf(saida, "Faturamento total:  R$ %.2f\n", faturamento_total);  // faturamento do periodo
    if (total_concluidas > 0) { // evita dividir por zero
        fprintf(saida, "Ticket medio:       R$ %.2f\n", faturamento_total / total_concluidas); // media por venda
    }
    fprintf(saida, "=====================================================\n");
}

void relatorioFaturamento(venda *vendas, int total_vendas) {
    limpaTela();
    desenhaBorda();
    printf("  FATURAMENTO POR PERIODO\n");
    desenhaBorda();
    printf("Para ver um unico dia, use a mesma data nas duas perguntas.\n\n");

    char texto_data[TAM_DATA]; // lerData devolve a data como texto "DD/MM/AAAA"
    time_t inicio, fim; // inicio e fim do periodo

    do { // repete ate a data inicial ser convertida com sucesso
        if (!lerData("Data inicial (DD/MM/AAAA): ", texto_data)) return; // le e valida a data (0 = entrada encerrada)
    } while (!dataParaTimeT(texto_data, 0, &inicio)); // repete se nao conseguir converter

    int periodo_ok; // 1 quando a data final e valida
    do { // repete ate a data final ser valida e igual ou posterior a inicial
        periodo_ok = 0; // ainda nao validou
        if (!lerData("Data final   (DD/MM/AAAA): ", texto_data)) return; // le e valida a data final
        if (dataParaTimeT(texto_data, 1, &fim)) { // converte para 23:59:59
            if (fim < inicio) { // data final antes da inicial?
                printf("Erro: a data final nao pode ser anterior a data inicial.\n");
            } else {
                periodo_ok = 1; // periodo valido
            }
        }
    } while (!periodo_ok); // repete ate o periodo ser valido

    limpaTela();
    escreverRelatorioFaturamento(stdout, vendas, total_vendas, inicio, fim); // mostra na tela

    FILE *arq = abrirArquivoRelatorio(ARQ_REL_FATURAMENTO); // abre o .txt do relatorio
    if (arq != NULL) {
        escreverRelatorioFaturamento(arq, vendas, total_vendas, inicio, fim); // salva no arquivo
        finalizarRelatorio(arq, ARQ_REL_FATURAMENTO); // fecha e avisa que salvou
    }
    pausar(); // espera o usuario apertar Enter
}

// ============================================================================
// RELATORIO 5 - LUCRO ESTIMADO DAS VENDAS
// lucro = (soma qtd x preco de venda) - desconto% - (soma qtd x preco de custo)
// ============================================================================
void escreverRelatorioLucro(FILE *saida, venda *vendas, int total_vendas) {
    cabecalhoRelatorio(saida, "LUCRO ESTIMADO DAS VENDAS"); // titulo + data

    int total_concluidas = 0; // quantas vendas entraram na conta
    double soma_bruto = 0.0, soma_desconto = 0.0, soma_custo = 0.0, soma_lucro = 0.0; // totais gerais
    char data[TAM_DATA]; // texto da data ("DD/MM/AAAA")

    fprintf(saida, "=================================================================\n");
    fprintf(saida, "%-6s | %-10s | %10s | %10s | %10s | %10s\n", // cabecalho da tabela
            "VENDA", "DATA", "BRUTO", "DESCONTO", "CUSTO", "LUCRO");
    fprintf(saida, "=================================================================\n");

    for (int i = 0; i < total_vendas; i++) {
        if (vendas[i].status != VENDA_CONCLUIDA) continue; // cancelada nao gera lucro

        double bruto = 0.0, custo = 0.0; // totais desta venda
        for (int j = 0; j < contarItensValidos(vendas[i]); j++) { // para cada item da venda
            bruto += vendas[i].itens[j].quantidade * vendas[i].itens[j].preco_unitario; // receita: qtd x preco de venda
            custo += vendas[i].itens[j].quantidade * vendas[i].itens[j].preco_custo; // custo: qtd x preco de custo
        }
        double valor_desconto = bruto * vendas[i].desconto / 100.0; // desconto e percentual
        double lucro = bruto - valor_desconto - custo; // LUCRO = bruto - desconto - custo

        formatarData(vendas[i].data, data); // data da venda em texto
        fprintf(saida, "%-6d | %-10s | %10.2f | %10.2f | %10.2f | %10.2f\n", // linha da venda
                vendas[i].codigo, data, bruto, valor_desconto, custo, lucro);

        total_concluidas++; // conta a venda
        soma_bruto += bruto; // acumula receita
        soma_desconto += valor_desconto; // acumula descontos
        soma_custo += custo; // acumula custo
        soma_lucro += lucro; // acumula lucro
    }

    fprintf(saida, "=================================================================\n");
    if (total_concluidas == 0) { // nenhuma venda no periodo?
        fprintf(saida, "Nenhuma venda concluida registrada.\n");
        return;
    }
    fprintf(saida, "Vendas consideradas: %d\n", total_concluidas); // quantas vendas
    fprintf(saida, "Receita bruta:       R$ %.2f\n", soma_bruto); // receita sem desconto
    fprintf(saida, "Descontos:           R$ %.2f\n", soma_desconto); // total de descontos
    fprintf(saida, "Custo dos produtos:  R$ %.2f\n", soma_custo); // custo total
    fprintf(saida, "Lucro estimado:      R$ %.2f\n", soma_lucro); // lucro total
    if (soma_bruto > 0.0) { // evita dividir por zero
        fprintf(saida, "Margem sobre a receita bruta: %.2f%%\n", soma_lucro / soma_bruto * 100.0); // %% imprime '%'
    }
}

void relatorioLucro(venda *vendas, int total_vendas) {
    limpaTela();
    escreverRelatorioLucro(stdout, vendas, total_vendas);

    FILE *arq = abrirArquivoRelatorio(ARQ_REL_LUCRO); // abre o .txt do relatorio
    if (arq != NULL) {
        escreverRelatorioLucro(arq, vendas, total_vendas);
        finalizarRelatorio(arq, ARQ_REL_LUCRO); // fecha e avisa que salvou
    }
    pausar(); // espera o usuario apertar Enter
}

// ============================================================================
// RELATORIO 6 - UNIDADES VENDIDAS POR CATEGORIA E DIA DA SEMANA
// + CATEGORIA COM MAIOR QUANTIDADE DE UNIDADES VENDIDAS
// ============================================================================
// Monta a tabela (apenas vendas concluidas), ordenada por total decrescente.
// Retorna 0 se faltar memoria.
int montarTabelaCategorias(venda *vendas, int total_vendas, linha_categoria **tabela, int *total_categorias) {
    *tabela = NULL; // comeca sem tabela
    *total_categorias = 0; // comeca com zero categorias

    long long total_itens = 0; // long long: a soma de itens pode passar do limite do int
    for (int i = 0; i < total_vendas; i++) {
        if (vendas[i].status == VENDA_CONCLUIDA) { // so vendas concluidas contam
            total_itens += contarItensValidos(vendas[i]); // soma os itens (maximo de linhas distintas)
        }
    }
    if (total_itens == 0) { // nada vendido: ranking vazio
        return 1;
    }

    linha_categoria *lista = malloc((size_t)total_itens * sizeof(linha_categoria)); // reserva memoria para a tabela de categorias
    if (lista == NULL) { // reserva memoria para a tabela
        return 0;
    }
    int quantidade_lista = 0; // quantas linhas ja foram criadas

    for (int i = 0; i < total_vendas; i++) {
        if (vendas[i].status != VENDA_CONCLUIDA) continue; // cancelada: pula

        int dia = diaDaSemana(vendas[i].data); // 0 a 6
        if (dia < 0 || dia > 6) continue;      // protecao extra

        for (int j = 0; j < contarItensValidos(vendas[i]); j++) { // para cada item da venda
            item_venda item = vendas[i].itens[j]; // copia o item atual

            int pos = -1; // procura a categoria (ignorando maiusculas/minusculas)
            for (int k = 0; k < quantidade_lista; k++) { // procura a categoria na lista
                if (compararStringsSemCase(lista[k].categoria, item.categoria) == 0) { // mesma categoria (ignora maiuscula/minuscula)?
                    pos = k; // guarda a posicao
                    break; // achou: para de procurar
                }
            }
            if (pos == -1) { // categoria nova: cria a linha zerada
                pos = quantidade_lista; // cria a linha no fim da lista
                snprintf(lista[pos].categoria, TAM_CATEGORIA, "%s", item.categoria); // guarda o nome da categoria
                for (int d = 0; d < 7; d++) { // para cada dia da semana
                    lista[pos].por_dia[d] = 0; // zera o contador do dia
                }
                lista[pos].total = 0; // zera o total
                quantidade_lista++; // agora a lista tem uma linha a mais
            }
            lista[pos].por_dia[dia] += item.quantidade; // soma no dia da semana da venda
            lista[pos].total += item.quantidade; // soma no total da categoria
        }
    }

    // Selection Sort decrescente por total (a 1a linha sera a categoria lider)
    for (int i = 0; i < quantidade_lista - 1; i++) { // Selection Sort: para cada posicao...
        int indice_maior = i; // ...assume que o maior esta aqui...
        for (int j = i + 1; j < quantidade_lista; j++) { // ...e compara com os seguintes
            if (lista[j].total > lista[indice_maior].total) { // achou categoria com mais unidades?
                indice_maior = j; // guarda o novo maior
            }
        }
        if (indice_maior != i) { // precisa trocar?
            linha_categoria temp = lista[i]; // troca (usa temp)
            lista[i] = lista[indice_maior];
            lista[indice_maior] = temp;
        }
    }

    *tabela = lista; // entrega a tabela ao chamador
    *total_categorias = quantidade_lista; // entrega o tamanho
    return 1;
}

void escreverRelatorioCategoria(FILE *saida, linha_categoria *tabela, int total_categorias) {
    const char *nomes_dias[7] = {"DOM", "SEG", "TER", "QUA", "QUI", "SEX", "SAB"}; // nomes na ordem 0 a 6

    cabecalhoRelatorio(saida, "VENDAS POR CATEGORIA/DIA"); // titulo + data

    if (total_categorias == 0) { // sem vendas
        fprintf(saida, "Nenhuma venda concluida registrada.\n");
        return;
    }

    fprintf(saida, "=========================================================================\n");
    fprintf(saida, "%-20s", "CATEGORIA"); // cabecalho: coluna da categoria
    for (int d = 0; d < 7; d++) { // para cada dia da semana
        fprintf(saida, " | %5s", nomes_dias[d]); // uma coluna por dia
    }
    fprintf(saida, " | %7s\n", "TOTAL"); // coluna do total
    fprintf(saida, "=========================================================================\n");

    for (int i = 0; i < total_categorias; i++) { // uma linha por categoria
        fprintf(saida, "%-20.20s", tabela[i].categoria); // nome da categoria
        for (int d = 0; d < 7; d++) { // para cada dia da semana
            fprintf(saida, " | %5lld", tabela[i].por_dia[d]); // unidades daquele dia
        }
        fprintf(saida, " | %7lld\n", tabela[i].total); // total da categoria
    }
    fprintf(saida, "=========================================================================\n");

    // Como a tabela esta ordenada, a 1a linha e a lider; varre para detectar empates
    long long maior_total = tabela[0].total; // tabela ordenada: a 1a e a lider
    int lideres = 0; // quantas categorias empatam no topo
    for (int i = 0; i < total_categorias; i++) { // uma linha por categoria
        if (tabela[i].total == maior_total) lideres++; // conta empates
    }
    if (lideres == 1) { // so uma lider?
        fprintf(saida, "Categoria mais vendida: %s (%lld unidades)\n", tabela[0].categoria, maior_total); // mostra a categoria mais vendida
    } else {
        fprintf(saida, "Empate entre %d categorias com %lld unidades cada:\n", lideres, maior_total); // avisa o empate
        for (int i = 0; i < total_categorias; i++) { // uma linha por categoria
            if (tabela[i].total == maior_total) fprintf(saida, " - %s\n", tabela[i].categoria); // lista as empatadas
        }
    }
}

void relatorioCategoriaDiaSemana(venda *vendas, int total_vendas) {
    limpaTela();
    linha_categoria *tabela = NULL; // ponteiro que recebera a tabela
    int total_categorias = 0; // tamanho da tabela

    if (!montarTabelaCategorias(vendas, total_vendas, &tabela, &total_categorias)) { // monta a tabela (0 = faltou memoria)
        printf("Erro: memoria insuficiente para gerar o relatorio.\n");
        pausar(); // espera o usuario apertar Enter
        return;
    }

    escreverRelatorioCategoria(stdout, tabela, total_categorias); // mostra na tela

    FILE *arq = abrirArquivoRelatorio(ARQ_REL_CATEGORIA); // abre o .txt do relatorio
    if (arq != NULL) {
        escreverRelatorioCategoria(arq, tabela, total_categorias); // salva no arquivo
        finalizarRelatorio(arq, ARQ_REL_CATEGORIA); // fecha e avisa que salvou
    }

    free(tabela); // libera a memoria do malloc
    pausar(); // espera o usuario apertar Enter
}

// MENU DE RELATORIOS 
// recebe os vetores de produtos e vendas.
void menuRelatorios(produto *produtos, int total_produtos, venda *vendas, int total_vendas) {
    int opcao; // opcao escolhida
    do { // repete o menu ate escolher 0
        limpaTela();
        desenhaBorda();
        printf("     MENU DE RELATORIOS\n");
        desenhaBorda();
        printf("1. Quantidade e valor total em estoque\n");
        printf("2. Produtos com estoque baixo ou zerado\n");
        printf("3. Ranking de produtos mais vendidos\n");
        printf("4. Vendas e faturamento por dia/periodo\n");
        printf("5. Lucro estimado das vendas\n");
        printf("6. Vendas por categoria e dia da semana\n");
        printf("0. Voltar\n");
        desenhaBorda();

        opcao = lerInteiro("Escolha uma opcao: ", 0, 6); // le a opcao validada (0 a 6)

        switch (opcao) { // chama o relatorio escolhido
            case 1: relatorioEstoque(produtos, total_produtos); break;
            case 2: relatorioEstoqueBaixo(produtos, total_produtos); break;
            case 3: relatorioRanking(vendas, total_vendas); break;
            case 4: relatorioFaturamento(vendas, total_vendas); break;
            case 5: relatorioLucro(vendas, total_vendas); break;
            case 6: relatorioCategoriaDiaSemana(vendas, total_vendas); break;
            case 0: break;
        }
    } while (opcao != 0); // volta ao menu principal quando for 0
}

// >>> FIM - RELATORIOS <<<

// FUNCAO PRINCIPAL
int main() {
    int total_produtos = 0;
    int capacidade_produtos = CAPACIDADE_INICIAL;
    produto *produtos = malloc(capacidade_produtos * sizeof(produto)); // reserva o vetor inicial de produtos na memoria

    if (produtos == NULL) { // malloc devolve NULL quando falta memoria
        printf("Erro critico: nao foi possivel alocar memoria para produtos.\n");
        return 1;
    }

    int total_vendas = 0;
    int capacidade_vendas = CAPACIDADE_INICIAL;
    venda *vendas = malloc(capacidade_vendas * sizeof(venda)); // reserva o vetor inicial de vendas na memoria

    if (vendas == NULL) {
        printf("Erro critico: nao foi possivel alocar memoria para vendas.\n");
        free(produtos); // libera o que ja foi reservado antes de sair com erro
        return 1;
    }
    int ok_produtos = carregarProdutos(&produtos, &total_produtos, &capacidade_produtos);
    int ok_vendas = carregarVendas(&vendas, &total_vendas, &capacidade_vendas);
    if (!ok_produtos || !ok_vendas) {
        pausar();   // para o aviso nao sumir quando o menu limpar a tela
    }
    int opcao;
    do {
        limpaTela();
        desenhaBorda();
        printf("   SISTEMA DE SUPERMERCADO\n");
        desenhaBorda();
        printf("1. Produtos\n");
        printf("2. Estoque\n");
        printf("3. Vendas\n");
        printf("4. Relatorios\n");
        printf("5. Sair\n");
        desenhaBorda();

        opcao = lerInteiro("Escolha uma opcao: ", 1, 5);

        switch (opcao) {
            case 1: menuProdutos(&produtos, &total_produtos, &capacidade_produtos); break;
            case 2: menuEstoque(produtos, total_produtos); break;
            case 3: menuVendas(&vendas, &total_vendas, &capacidade_vendas, produtos, total_produtos); break;
            case 4: menuRelatorios(produtos, total_produtos, vendas, total_vendas); break;
            case 5: printf("\nEncerrando o sistema...\n");
                    salvarProdutos(produtos, total_produtos); //salva os produtos ao sair
                    salvarVendas(vendas, total_vendas); //salva as vendas ao sair
            break;
        }
    } while (opcao != 5);

    free(produtos); // devolve a memoria dos produtos ao sistema
    produtos = NULL; // evita ponteiro solto apontando para memoria liberada
    free(vendas); // devolve a memoria das vendas ao sistema
    vendas = NULL; // evita ponteiro solto

    return 0;
}
