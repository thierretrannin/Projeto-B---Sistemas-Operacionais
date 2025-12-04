/*
================================================================================
ARQUIVO: process.hpp
--------------------------------------------------------------------------------
PROPÓSITO GERAL
- Declarar o tipo `Process` (modelo de uma tarefa/processo do simulador) e
  utilitários associados ao *console* (ex.: conversão de cor hexadecimal para
  sequências ANSI que colorizam o texto impresso no terminal).

POR QUE EXISTE
- O simulador manipula uma lista de `Process` (nome, chegada, duração, etc.).
  Centralizar essa definição aqui evita repetição nos demais arquivos.
================================================================================
*/

#ifndef PROCESS_HPP // se a macro PROCESS_HPP NÃO estiver definida...
#define PROCESS_HPP // ...define agora

/* std::iostream  → entrada/saída no console (std::cout, std::cerr).
   std::vector    → lista dinâmica usada para coleções de processos.
   std::string    → manipulação de textos (nomes, cores, etc.). */
#include <iostream>
#include <vector>
#include <string>

// -----------------------------------------------------------------------------
// hex_to_ansi(hex)
// -----------------------------------------------------------------------------
// Converte uma cor em formato hexadecimal (ex.: "#FFAA00") em uma sequência
// ANSI de 24 bits para colorir *fontes* no terminal. Caso o formato seja
// inválido, retorna a sequência de *reset* (sem cor).
//  - Parâmetro: `hex` → string "#RRGGBB"
//  - Retorno: sequência ANSI (ex.: "\033[38;2;R;G;Bm")
// Observação: essa é uma conveniência para o *print* colorido dos processos.
// -----------------------------------------------------------------------------
inline std::string hex_to_ansi(const std::string& hex) {
    if (hex.size() != 7 || hex[0] != '#') return "\033[0m"; // fallback: reset
    int r = std::stoi(hex.substr(1, 2), nullptr, 16);
    int g = std::stoi(hex.substr(3, 2), nullptr, 16);
    int b = std::stoi(hex.substr(5, 2), nullptr, 16);
    return "\033[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
}

// -----------------------------------------------------------------------------
// struct Process
// -----------------------------------------------------------------------------
// Representa uma tarefa a ser escalonada. Os campos são carregados a partir do
// arquivo de configuração
//  - name         : identificador textual (ex.: "A", "t01")
//  - color        : cor ("#RRGGBB") usada no Gantt e na saída do console
//  - arrival_time : instante (tick) em que o processo entra no sistema
//  - duration     : tempo total de CPU necessário (em ticks)
//  - priority     : prioridade (maior valor = mais prioritário, no PRIOP)
//  - dependency   : campo livre (não usado pelos algoritmos atuais, mas
//                   preservado para extensões — ex.: pré-requisitos)
// -----------------------------------------------------------------------------
struct Process {
    std::string name;
    std::string color;
    int arrival_time;
    int duration;
    int priority;
    std::string dependency;

    // Construtor padrão (necessário para vetores, etc.)
    Process() = default;

    // Construtor de conveniência para montar o objeto em uma linha
    Process(const std::string& n, const std::string& c,
            int arr, int dur, int pri, const std::string& dep)
        : name(n), color(c), arrival_time(arr),
          duration(dur), priority(pri), dependency(dep) {}
};

// -----------------------------------------------------------------------------
// show_processes(processes)
// -----------------------------------------------------------------------------
// Função de depuração/inspeção: imprime todos os processos carregados com
// suas propriedades formatadas e coloridas.
// -----------------------------------------------------------------------------
inline void show_processes(const std::vector<Process>& processes) {
    std::cout << "\nProcessos carregados:\n";
    for (auto& p : processes) {
        std::string color = hex_to_ansi(p.color);
        std::cout << color
                << " - " << p.name
                << " | Chegada: " << p.arrival_time
                << " | Duracao: " << p.duration
                << " | Prioridade: " << p.priority
                << "\033[0m\n";
    }
}

#endif
