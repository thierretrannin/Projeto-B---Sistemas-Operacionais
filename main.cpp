/*
================================================================================
ARQUIVO: main.cpp
--------------------------------------------------------------------------------
PROPÓSITO GERAL
- Ponto de entrada do programa. Carrega o arquivo de configuração, interpreta a
  linha de cabeçalho (algoritmo;quantum), cria o vetor de `Process` e delega a
  execução para o algoritmo escolhido (FIFO/SRTF/PRIOP), produzindo a saída no
  console e o Gantt (SVG).

FORMATO DO ARQUIVO DE CONFIGURAÇÃO (ex.: config.txt)
- Primeira linha:  "ALGO;QUANTUM"  → ALGO ∈ { FIFO, SRTF, PRIOP }
  * Ex.: "FIFO;0" ou "PRIOP;0".
- Demais linhas:
  "Nome;#RRGGBB;Chegada;Duracao;Prioridade;Dependencia"
  * Ex.: "A;#1f77b4;0;5;2;-"
================================================================================
*/

/* std::iostream  → mensagens ao usuário/erros.
   std::fstream   → leitura do arquivo de configuração.
   std::sstream   → parsing de linhas por campos (separados por ';').
   std::vector    → armazenamento dos processos carregados.
   std::string    → manipulação de textos (campos do config).
   "process.hpp"  → tipo Process usado no vetor.
   "scheduler.hpp"→ chamadas dos algoritmos */
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include "process.hpp"
#include "scheduler.hpp"

int main() {
    std::ifstream file("config.txt"); // Abre o arquivo de configuração padrão
    if (!file.is_open()) {
        std::cerr << "Erro ao abrir o arquivo de configuracao!\n";
        return 1; // encerra com erro se o arquivo não existir
    }

    std::string line; // buffer para linhas do arquivo
    std::getline(file, line); // Primeira linha: algoritmo e quantum
    std::string algorithm; // nome do algoritmo lido da primeira linha
    int quantum = 0; // quantum lido

    // Lê a primeira linha (ALGO;QUANTUM)
    {
        std::stringstream header(line); // cria uma visão "por campos" da linha
        std::getline(header, algorithm, ';'); // até o primeiro ';' → algoritmo
        std::string q; // armazena campo textual do quantum
        if (std::getline(header, q, ';') && !q.empty())
            quantum = std::stoi(q); // converte para inteiro se presente
    }

    std::vector<Process> processes;

    // Ler cada linha e criar processos
    while (std::getline(file, line)) {
        if (line.empty()) continue; // ignora linhas em branco
        std::stringstream ss(line);
        std::string name, color, dep; // campos textuais
        int arrival, duration, priority; 

        // Campos separados por ';' exatamente nesta ordem:
        // Nome ; #RRGGBB ; Chegada ; Duracao ; Prioridade ; Dependencia
        std::getline(ss, name, ';');
        std::getline(ss, color, ';');
        std::string s_arr, s_dur, s_pri;
        std::getline(ss, s_arr, ';');
        std::getline(ss, s_dur, ';');
        std::getline(ss, s_pri, ';');
        std::getline(ss, dep, ';');

        // Converte os numéricos
        arrival = std::stoi(s_arr);
        duration = std::stoi(s_dur);
        priority = std::stoi(s_pri);

        // Constrói e adiciona ao vetor
        processes.emplace_back(name, color, arrival, duration, priority, dep);
    }

    file.close(); // fecha o arquivo — a partir daqui usamos apenas `processes`

    std::cout << "Algoritmo: " << algorithm << "\nQuantum: " << quantum << "\n";
    show_processes(processes);

    // Escolha do modo
    std::cout << "\nSelecione o modo de execucao:\n"
                "  1) Execucao passo-a-passo\n"
                "  2) Execucao completa\n> ";
    std::string _mode;
    std::getline(std::cin, _mode);
    if (_mode == "1") {
        run_step_by_step(algorithm, processes);
        return 0;
    }

    //Desvia para o algoritmo escolhido
    select_algorithm(algorithm, processes);

    return 0; // encerra normalmente
}
