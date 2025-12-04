/*
================================================================================
ARQUIVO: scheduler.hpp
--------------------------------------------------------------------------------
PROPÓSITO GERAL
- Implementar utilidades de visualização (linha do tempo textual e Gantt SVG)
  e os algoritmos de escalonamento: FIFO/FCFS, SRTF (preemptivo) e PRIOP
  (prioridade preemptiva).

VISÃO DE ALTO NÍVEL
- As simulações preenchem três vetores paralelos:
    * exec_names  : nome do processo executando em cada *trecho*
    * start_times : início (tick) do trecho
    * end_times   : fim   (tick) do trecho
  Um "trecho" é uma fatia contígua de CPU dedicada a um processo.
- O Gantt em SVG é gerado a partir desses vetores, organizando e mesclando as
  fatias por processo e desenhando, entre elas, períodos de espera (cinza).
*/

// evita que scheduler.hpp seja processado mais de uma vez no mesmo .cpp
#pragma once
/* "process.hpp"   → definição de Process e utilitários (ex.: hex_to_ansi).
   std::vector     → armazena trechos do Gantt e listas temporárias.
   std::iostream   → logs informativos durante a simulação.
   std::algorithm  → utilidades como std::sort, std::max, etc.
   std::unordered_map → mapas rápidos (ex.: nome → cor ANSI).
   std::fstream    → grava o arquivo SVG do gráfico de Gantt.
   std::climits    → constantes de limites (ex.: INT_MAX). */
#include "process.hpp"
#include <vector>
#include <iostream>
#include <algorithm>
#include <unordered_map>
#include <climits>
#include <numeric>
#include <iomanip>

// -----------------------------------------------------------------------------
// draw_timeline(...)
// -----------------------------------------------------------------------------
// Imprime uma representação textual da linha do tempo (útil para depuração
// rápida no console). Cada entrada corresponde a um trecho CPU de um processo.
// Parâmetros:
//  - exec_names, start_times, end_times : vetores paralelos com os trechos
//  - processes (opcional): usado apenas para colorir por nome
// -----------------------------------------------------------------------------
inline void draw_timeline(
    const std::vector<std::string>& exec_names,
    const std::vector<int>& start_times,
    const std::vector<int>& end_times,
    const std::vector<Process>& processes = {}
) {
    std::cout << "\n=== Linha do Tempo ===\n";

    // Mapeia nome → cor ANSI apenas para melhorar a leitura no terminal
    auto hex_to_ansi = [](const std::string& hex) -> std::string {
        if (hex.size() != 7 || hex[0] != '#') return "\033[0m";
        int r = std::stoi(hex.substr(1, 2), nullptr, 16);
        int g = std::stoi(hex.substr(3, 2), nullptr, 16);
        int b = std::stoi(hex.substr(5, 2), nullptr, 16);
        return "\033[38;2;" + std::to_string(r) + ";" + std::to_string(g) + ";" + std::to_string(b) + "m";
    };

    std::unordered_map<std::string, std::string> color_map;
    for (const auto& p : processes)
        color_map[p.name] = hex_to_ansi(p.color);


    // Linha detalhada: "Tempo S - E -> Nome"
    for (size_t i = 0; i < exec_names.size(); ++i) {
        std::string name = exec_names[i];
        int start = start_times[i];
        int end = end_times[i];
        std::string color = color_map.count(name) ? color_map[name] : "\033[0m";
        std::cout << color << "Tempo " << start << " - " << end << " -> " << name << "\033[0m\n";
    }

    // Linha compacta: apenas a sequência de quem rodou
    std::cout << "\nCPU: ";
    for (const auto& name : exec_names) {
        std::string color = color_map.count(name) ? color_map[name] : "\033[0m";
        std::cout << color << "[" << name << "]" << "\033[0m";
    }
    std::cout << "\n";
}

// -----------------------------------------------------------------------------
// save_gantt_svg(filename, exec_names, start_times, end_times, processes)
// -----------------------------------------------------------------------------
// Gera um arquivo SVG com o gráfico de Gantt:
// 1) Desenha grade e eixos com setas.
// 2) Para cada processo, coleta seus trechos CPU, ordena e mescla trechos
//    contíguos. Entre trechos executados, preenche "espera" (cinza).
// 3) Imprime marcas de tempo no eixo X e o rótulo do eixo.
// -----------------------------------------------------------------------------
inline void save_gantt_svg(const std::string& filename,
                           const std::vector<std::string>& exec_names,
                           const std::vector<int>& start_times,
                           const std::vector<int>& end_times,
                           const std::vector<Process>& processes,
                           int current_time = -1) // << NOVO
{
    std::ofstream out(filename);
    if (!out.is_open()) {
        std::cerr << "Erro ao criar arquivo SVG: " << filename << "\n";
        return;
    }

    // --- Parâmetros de layout do desenho ---
    const int width_per_unit = 60; // largura (px) por tick
    const int bar_height     = 40; // altura de cada barra de processo
    const int spacing        = 20; // espaçamento vertical entre barras
    const int left_margin    = 80; // margem esquerda para labels
    const int top_margin     = 60; // margem superior (título/eixos)

    int total_time = 0;
    if (!end_times.empty()) total_time = std::max(total_time, end_times.back());
    if (current_time >= 0)  total_time = std::max(total_time, current_time);

    const int num_procs = (int)processes.size();
    const int svg_width  = left_margin + width_per_unit * (total_time + 2);
    const int svg_height = top_margin + (bar_height + spacing) * num_procs + 100;

    // Cabeçalho do documento SVG + fundo branco
    out << "<svg xmlns='http://www.w3.org/2000/svg' width='" << svg_width
        << "' height='" << svg_height << "'>\n";
    out << "<rect width='100%' height='100%' fill='white'/>\n";

    // Grade vertical leve, para leitura dos tempos
    for (int t = 0; t <= total_time; ++t) {
        int x = left_margin + t * width_per_unit;
        out << "<line x1='" << x << "' y1='" << top_margin - 20
            << "' x2='" << x << "' y2='" << (svg_height - 80)
            << "' stroke='#eee' stroke-width='1' stroke-dasharray='2,2'/>\n";
    }

    // Definições de setas para os eixos X e Y
    out << "<defs>"
           "<marker id='arrow-right' markerWidth='10' markerHeight='10' refX='5' refY='3' orient='auto'>"
           "<path d='M0,0 L0,6 L9,3 z' fill='black'/></marker>"
           "<marker id='arrow-up' markerWidth='10' markerHeight='10' refX='5' refY='3' orient='auto'>"
           "<path d='M0,6 L9,3 L0,0 z' fill='black'/></marker>"
        "</defs>\n";

    // eixos
    out << "<line x1='" << left_margin - 10 << "' y1='" << (svg_height - 80)
        << "' x2='" << (svg_width - 40)
        << "' y2='" << (svg_height - 80)
        << "' stroke='black' stroke-width='2' marker-end='url(#arrow-right)' />\n";
    out << "<line x1='" << (left_margin - 40)
        << "' y1='" << (svg_height - 80)
        << "' x2='" << (left_margin - 40)
        << "' y2='" << (top_margin - 30)
        << "' stroke='black' stroke-width='2' marker-end='url(#arrow-up)' />\n";

    // Barras por processo (cada linha do Gantt)
    for (size_t i = 0; i < processes.size(); ++i) {
        const auto& P = processes[i];
        const std::string& pname = P.name; // rótulo exibido
        const std::string& color = P.color; // cor do bloco de CPU
        const int arrival = P.arrival_time; // chegada

        const int y = svg_height - 80 - ((int)i + 1) * (bar_height + spacing);

        // Juntar/ordenar as fatias de CPU desse processo
        std::vector<std::pair<int,int>> execs; // (start,end) por fatia
        for (size_t j = 0; j < exec_names.size(); ++j)
            if (exec_names[j] == pname)
                execs.emplace_back(start_times[j], end_times[j]);
        std::sort(execs.begin(), execs.end());

        // unificar execuções contíguas
        std::vector<std::pair<int,int>> merged;
        if (!execs.empty()) {
            int s = execs[0].first, e = execs[0].second;
            for (size_t k = 1; k < execs.size(); ++k) {
                if (execs[k].first == e) e = execs[k].second;
                else { merged.emplace_back(s, e); s = execs[k].first; e = execs[k].second; }
            }
            merged.emplace_back(s, e);
        }

        // label do processo
        out << "<text x='" << (left_margin - 60)
            << "' y='" << (y + bar_height / 2 + 6)
            << "' font-size='16' font-family='Arial' fill='black'>"
            << pname << "</text>\n";

        const int now = (current_time >= 0 ? current_time : (end_times.empty()? 0 : end_times.back()));

        // caso 1: ainda sem execuções — pintar espera se já chegou
        if (merged.empty()) {
            if (now > arrival) {
                int wait_x = left_margin + arrival * width_per_unit;
                int wait_w = (now - arrival) * width_per_unit;
                out << "<rect x='" << wait_x << "' y='" << y
                    << "' width='" << wait_w << "' height='" << bar_height
                    << "' fill='#d3d3d3' stroke='black' stroke-width='0.5'/>\n";
            }
            continue;
        }

        // caso 2: com execuções — pintar (I) esperas até agora e (II) execs até agora
        int last_end = arrival;
        int executed_so_far = 0;

        for (auto [start, end] : merged) {
            int clamped_start = std::min(start, now);
            int clamped_end   = std::min(end,   now);

            // Espera antes do próximo processamento (até o agora)
            int wait_start = last_end;
            int wait_end   = std::min(start, now);
            if (wait_end > wait_start && wait_end > arrival) {
                int wait_x = left_margin + wait_start * width_per_unit;
                int wait_w = (wait_end - wait_start) * width_per_unit;
                out << "<rect x='" << wait_x << "' y='" << y
                    << "' width='" << wait_w << "' height='" << bar_height
                    << "' fill='#d3d3d3' stroke='black' stroke-width='0.5'/>\n";
            }

            if (clamped_end > clamped_start) {
                int x = left_margin + clamped_start * width_per_unit;
                int w = (clamped_end - clamped_start) * width_per_unit;
                out << "<rect x='" << x << "' y='" << y
                    << "' width='" << w << "' height='" << bar_height
                    << "' fill='" << color
                    << "' stroke='black' stroke-width='1'/>\n";
                executed_so_far += (clamped_end - clamped_start);
            }

            last_end = std::max(last_end, clamped_end);
            if (now < start) break;
        }

        int total_duration = P.duration;
        if (executed_so_far < total_duration && now > last_end && now > arrival) {
            int wait_x = left_margin + last_end * width_per_unit;
            int wait_w = (now - last_end) * width_per_unit;
            out << "<rect x='" << wait_x << "' y='" << y
                << "' width='" << wait_w << "' height='" << bar_height
                << "' fill='#d3d3d3' stroke='black' stroke-width='0.5'/>\n";
        }
    }

    // marcas do eixo X
    for (int t = 0; t <= total_time; ++t) {
        int x = left_margin + t * width_per_unit;
        out << "<text x='" << x << "' y='" << (svg_height - 50)
            << "' font-size='14' font-family='Arial' text-anchor='middle' fill='black'>"
            << t << "</text>\n";
    }
    out << "<text x='" << (svg_width / 2)
        << "' y='" << (svg_height - 20)
        << "' font-size='18' font-family='Arial' text-anchor='middle' fill='black'>t</text>\n";

    out << "</svg>\n";
    out.close();
    std::cout << "[atualizado] " << filename << "\n";
}

// -----------------------------------------------------------------------------
// simulate_fifo(processes)
// -----------------------------------------------------------------------------
// Algoritmo FCFS/FIFO (não-preemptivo):
// 1) Ordena por chegada.
// 2) Para cada processo, calcula início = max(agora, chegada), fim = início + duração.
// 3) Acumula estatísticas (espera e tempo de vida) e alimenta os vetores do Gantt.
// 4) Imprime linha do tempo + salva SVG.
// -----------------------------------------------------------------------------
inline void simulate_fifo(std::vector<Process> processes) {
    std::cout << "\n=== Simulacao FIFO ===\n";

    std::vector<std::string> exec_names; // sequência de nomes (1 registro por trecho)
    std::vector<int> start_times, end_times; // inícios/fins dos trechos

    int current_time = 0; // relógio global
    double total_wait = 0.0, total_turnaround = 0.0; // estatísticas

    // Ordenar por chegada: garante execução na ordem FCFS
    std::sort(processes.begin(), processes.end(),
        [](const Process& a, const Process& b) { return a.arrival_time < b.arrival_time; });

    // Para cada processo na ordem
    for (auto& p : processes) {
        int start = std::max(current_time, p.arrival_time); // respeita chegada
        int finish = start + p.duration; // fim = início + CPU necessária
        int wait = start - p.arrival_time; // tempo em fila/espera
        int turnaround = finish - p.arrival_time; // vida total no sistema

        // Alimenta os dados de execução
        exec_names.push_back(p.name);
        start_times.push_back(start);
        end_times.push_back(finish);

        // *Print* colorido com os números de interesse
        std::string color = hex_to_ansi(p.color);
        std::cout << color
                  << "Processo " << p.name
                  << " | Inicio: " << start
                  << " | Fim: " << finish
                  << " | Espera: " << wait
                  << " | Tempo de vida: " << turnaround
                  << "\033[0m\n";

        total_wait += wait;
        total_turnaround += turnaround;
        current_time = finish; // avança relógio
    }

    int n = (int)processes.size();
    std::cout << "\nMedia de espera: " << (total_wait / n) << "\n";
    std::cout << "Media de tempo de vida: " << (total_turnaround / n) << "\n";

    draw_timeline(exec_names, start_times, end_times, processes); // texto (debug)
    save_gantt_svg("gantt.svg", exec_names, start_times, end_times, processes); // SVG
}

// -----------------------------------------------------------------------------
// simulate_srtf(processes)
// -----------------------------------------------------------------------------
// Algoritmo SRTF (Shortest Remaining Time First — preemptivo):
//  - Em cada *tick*, escolhe entre os processos *prontos* aquele com MENOR
//    tempo restante. Preempção acontece sempre que um novo processo chega com
//    restante menor do que o que está rodando.
// -----------------------------------------------------------------------------
inline void simulate_srtf(std::vector<Process> processes) {
    std::cout << "\n=== Simulacao SRTF ===\n";

    int n = (int)processes.size();
    std::vector<int> remaining(n); // CPU restante de cada processo
    for (int i = 0; i < n; ++i)
        remaining[i] = processes[i].duration;

    int finished = 0; // quantos terminaram
    int time = 0; // relógio global
    double total_wait = 0.0, total_turnaround = 0.0; //estatísticas
    std::vector<std::string> exec_names; // fatias de execução
    std::vector<int> start_times, end_times; // inícios/fins das fatias

    // Ordenar por tempo de chegada
    std::sort(processes.begin(), processes.end(),
        [](const Process& a, const Process& b) { return a.arrival_time < b.arrival_time; });

    std::vector<int> finish_time(n, 0);

    while (finished < n) {
        int idx = -1; // candidato a rodar neste tick
        int best_time = INT_MAX; // melhor (menor) restante visto

        // Seleção linear: pega o pronto com menor restante
        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival_time <= time && remaining[i] > 0) {
                if (remaining[i] < best_time) {
                    best_time = remaining[i];
                    idx = i;
                }
            }
        }

        if (idx == -1) { time++; continue; } // ninguém pronto → *ocioso* avança 1 tick e tenta de novo

        // Registra um novo trecho de execução (1 tick)
        exec_names.push_back(processes[idx].name);
        start_times.push_back(time);
        remaining[idx]--; // consome 1 unidade de CPU
        time++; // avança relógio
        end_times.push_back(time);

        if (remaining[idx] == 0) { // terminou neste tick?
            finished++;
            finish_time[idx] = time;
        }
    }

    std::cout << "\n";

    // Impressão dos resultados por processo
    for (int i = 0; i < n; ++i) {
        int finish = finish_time[i];
        int wait = finish - processes[i].arrival_time - processes[i].duration;
        int turnaround = finish - processes[i].arrival_time;

        total_wait += wait;
        total_turnaround += turnaround;

        std::string color = hex_to_ansi(processes[i].color);
        std::cout << color
                  << "Processo " << processes[i].name
                  << " | Inicio: " << processes[i].arrival_time
                  << " | Fim: " << finish
                  << " | Espera: " << wait
                  << " | Tempo de vida: " << turnaround
                  << "\033[0m\n";
    }

    std::cout << "\nMedia de espera: " << (total_wait / n) << "\n";
    std::cout << "Media de tempo de vida: " << (total_turnaround / n) << "\n";

    draw_timeline(exec_names, start_times, end_times, processes);
    save_gantt_svg("gantt.svg", exec_names, start_times, end_times, processes);
}

// -----------------------------------------------------------------------------
// simulate_priority_preemptive
// -----------------------------------------------------------------------------
// Prioridade preemptiva:
//  - A cada tick, entre os *prontos*, escolhe o de MAIOR prioridade (inteiro).
//  - Em caso de empate, o critério aqui favorece quem chegou mais cedo.
//  - Quando um novo processo chega com prioridade superior, ocorre preempção.
// -----------------------------------------------------------------------------
inline void simulate_priority_preemptive(std::vector<Process> processes) {
    std::cout << "\n=== Simulacao Prioridade Preemptiva ===\n";

    int n = (int)processes.size();
    std::vector<int> remaining(n);
    for (int i = 0; i < n; ++i)
        remaining[i] = processes[i].duration;

    int finished = 0;
    int time = 0;
    double total_wait = 0.0, total_turnaround = 0.0;
    std::vector<std::string> exec_names;
    std::vector<int> start_times, end_times;
    std::vector<int> finish_time(n, 0);

    while (finished < n) {
        int idx = -1; // índice do escolhido
        int highest_priority = -1; // maior prioridade vista

        // Seleção linear: pega o pronto com maior prioridade
        for (int i = 0; i < n; ++i) {
            if (processes[i].arrival_time <= time && remaining[i] > 0) {
                if (processes[i].priority > highest_priority) {
                    highest_priority = processes[i].priority;
                    idx = i;
                }
            }
        }

        if (idx == -1) { time++; continue; } // *ocioso*

        // Um tick de CPU para o escolhido
        exec_names.push_back(processes[idx].name);
        start_times.push_back(time);
        remaining[idx]--;
        time++;
        end_times.push_back(time);

        if (remaining[idx] == 0) {
            finished++;
            finish_time[idx] = time;
        }
    }

    std::cout << "\n";

    // Impressão idêntica ao FIFO
    for (int i = 0; i < n; ++i) {
        int finish = finish_time[i];
        int wait = finish - processes[i].arrival_time - processes[i].duration;
        int turnaround = finish - processes[i].arrival_time;

        total_wait += wait;
        total_turnaround += turnaround;

        std::string color = hex_to_ansi(processes[i].color);
        std::cout << color
                  << "Processo " << processes[i].name
                  << " | Inicio: " << processes[i].arrival_time
                  << " | Fim: " << finish
                  << " | Espera: " << wait
                  << " | Tempo de vida: " << turnaround
                  << "\033[0m\n";
    }

    std::cout << "\nMedia de espera: " << (total_wait / n) << "\n";
    std::cout << "Media de tempo de vida: " << (total_turnaround / n) << "\n";

    draw_timeline(exec_names, start_times, end_times, processes);
    save_gantt_svg("gantt.svg", exec_names, start_times, end_times, processes);
}

// -----------------------------------------------------------------------------
// select_algorithm(algorithm, processes)
// -----------------------------------------------------------------------------
// Seleciona e executa o algoritmo de escalonamento informado.
// Aceita "FIFO", "SRTF" e "PRIOP" (case-insensitive). Normaliza o nome para
// maiúsculas e encaminha para a simulação correspondente. Caso não reconheça,
// registra uma mensagem no console e não executa nenhuma simulação.
// Parâmetros:
//  - algorithm : nome do algoritmo (qualquer caixa; ex.: "fifo", "SRTF", "priop")
//  - processes : vetor de processos de entrada (não é modificado aqui)
inline void select_algorithm(const std::string& algorithm,
                             const std::vector<Process>& processes)
{
    std::string up = algorithm;
    std::transform(up.begin(), up.end(), up.begin(), ::toupper);

    if (up == "FIFO") {
        simulate_fifo(processes);
    } else if (up == "SRTF") {
        simulate_srtf(processes);
    } else if (up == "PRIOP") {
        simulate_priority_preemptive(processes);
    } else {
        std::cout << "\nAlgoritmo nao reconhecido: " << algorithm << "\n";
    }
}

// -----------------------------------------------------------------------------
// print_tick_state
// -----------------------------------------------------------------------------
/**
 * Imprime o estado de todos os processos no tick atual.
 *
 * Mostra, por linha, nome, restante de CPU e status:
 *  - "Nova"        : t < arrival_time
 *  - "Executando"  : índice == running_idx
 *  - "Suspensa"    : chegou (t >= arrival) e não terminou e não está executando
 *  - "Terminada"   : remaining[i] == 0
 *
 * As linhas são coloridas via Process::color (ANSI). Não altera estado.
 *
 * @param t            Tick (tempo) atual.
 * @param running_idx  Índice do processo em CPU neste tick, ou -1 se ocioso.
 * @param remaining    CPU restante por processo (alinhado a procs_sorted).
 * @param procs_sorted Vetor de processos ordenado (mesma ordem de 'remaining').
 */

inline void print_tick_state(int t,
                             int running_idx,
                             const std::vector<int>& remaining,
                             const std::vector<Process>& procs_sorted)
{
    std::cout << "\n== Tick t=" << t << " ==\n";
    for (size_t i = 0; i < procs_sorted.size(); ++i) {
        const auto& p = procs_sorted[i];
        std::string status;
        if (t < p.arrival_time)           status = "Nova";
        else if (remaining[i] == 0)       status = "Terminada";
        else if ((int)i == running_idx)   status = "Executando";
        else                              status = "Suspensa";

        std::string color = hex_to_ansi(p.color);
        std::cout << color
                  << std::left << std::setw(4) << p.name
                  << " | Restante=" << std::setw(2) << remaining[i]
                  << " | " << status
                  << "\033[0m\n";
    }
}

// -----------------------------------------------------------------------------
// ppick_next_fifo
// -----------------------------------------------------------------------------
/**
 * Seleciona o próximo processo segundo FIFO.
 *
 * Regras:
 *  - Se running_idx >= 0 e remaining[running_idx] > 0, mantém o atual.
 *  - Caso contrário, dentre os prontos (arrival <= time), escolhe o de menor
 *    arrival_time (desempate: menor índice).
 *
 * @param running_idx Processo que estava executando no tick anterior, ou -1.
 * @param time        Tick atual.
 * @param remaining   CPU restante por processo.
 * @param procs       Processos (esperado ordenados por arrival_time).
 * @return int Índice do escolhido ou -1 se nenhum processo está pronto.
 * 
 */

inline int pick_next_fifo(int running_idx, int time,
                          const std::vector<int>& remaining,
                          const std::vector<Process>& procs)
{
    // FIFO: se há alguém rodando, mantém até terminar
    if (running_idx >= 0 && remaining[running_idx] > 0) return running_idx;

    // senão, escolhe o pronto com menor tempo de chegada
    int best = -1;
    int best_arrival = INT_MAX;
    for (int i = 0; i < (int)procs.size(); ++i) {
        if (procs[i].arrival_time <= time && remaining[i] > 0) {
            if (procs[i].arrival_time < best_arrival) {
                best_arrival = procs[i].arrival_time;
                best = i;
            }
        }
    }
    return best; // -1 se ninguém pronto
}

// -----------------------------------------------------------------------------
// pick_next_srtf
// -----------------------------------------------------------------------------
/**
 * Seleciona o próximo processo segundo SRTF (preemptivo).
 *
 * Regra: dentre os prontos (arrival <= time) com remaining > 0, escolhe o de
 * menor 'remaining' (desempate: menor arrival_time / menor índice).
 *
 * @param running_idx Ignorado para a decisão (SRTF permite troca a cada tick).
 * @param time        Tick atual.
 * @param remaining   CPU restante por processo.
 * @param procs       Processos (esperado ordenados por arrival_time).
 * @return int Índice do escolhido ou -1 se nenhum processo está pronto.
 *
 */
inline int pick_next_srtf(int /*running_idx*/, int time,
                          const std::vector<int>& remaining,
                          const std::vector<Process>& procs)
{
    int best = -1;
    int best_rem = INT_MAX;
    for (int i = 0; i < (int)procs.size(); ++i) {
        if (procs[i].arrival_time <= time && remaining[i] > 0) {
            if (remaining[i] < best_rem) {
                best_rem = remaining[i];
                best = i;
            }
        }
    }
    return best;
}

// -----------------------------------------------------------------------------
// pick_next_priop
// -----------------------------------------------------------------------------0
/**
 * Seleciona o próximo processo por prioridade (preemptivo).
 *
 * Regra: dentre os prontos (arrival <= time) com remaining > 0, escolhe o de
 * MAIOR 'priority'. Empate: menor arrival_time e depois menor índice.
 *
 * @param running_idx Ignorado para a decisão (preempção a cada tick).
 * @param time        Tick atual.
 * @param remaining   CPU restante por processo.
 * @param procs       Processos (esperado ordenados por arrival_time).
 * @return int Índice do escolhido ou -1 se nenhum processo está pronto.
 *
 */

inline int pick_next_priop(int /*running_idx*/, int time,
                           const std::vector<int>& remaining,
                           const std::vector<Process>& procs)
{
    int best = -1;
    int best_pri = INT_MIN;
    int best_arrival = INT_MAX; // desempate por chegada
    for (int i = 0; i < (int)procs.size(); ++i) {
        if (procs[i].arrival_time <= time && remaining[i] > 0) {
            if (procs[i].priority > best_pri ||
               (procs[i].priority == best_pri && procs[i].arrival_time < best_arrival)) {
                best_pri = procs[i].priority;
                best_arrival = procs[i].arrival_time;
                best = i;
            }
        }
    }
    return best;
}

// -----------------------------------------------------------------------------
// run_step_by_step
// -----------------------------------------------------------------------------
/**
 * @brief Executa o simulador no modo passo-a-passo (tick a tick).
 *
 * A cada tick:
 *  - escolhe o processo conforme 'algorithm' ("FIFO", "SRTF", "PRIOP");
 *  - consome 1 unidade de CPU se houver escolhido;
 *  - imprime o estado de TODOS (Nova/Suspensa/Executando/Terminada);
 *  - atualiza o Gantt parcial em GANTT_OUTPUT_FILE (inclui espera em cinza);
 *  - aguarda ENTER do usuário; 'q' + ENTER encerra antecipadamente.
 *
 * Pré-condições:
 *  - 'processes' é copiado e reordenado por arrival_time internamente.
 *
 * Efeitos colaterais:
 *  - Grava/reescreve o SVG a cada tick; emite logs no stdout.
 *
 * @param algorithm  Nome do algoritmo ("FIFO", "SRTF", "PRIOP"; case-insensitive).
 * @param processes  Vetor de processos de entrada (copiado internamente).
 * @return void
 *
 */

inline void run_step_by_step(const std::string& algorithm,
                             std::vector<Process> processes)
{
    // Ordena por chegada para uma visualização consistente
    std::sort(processes.begin(), processes.end(),
              [](const Process& a, const Process& b){
                  if (a.arrival_time != b.arrival_time) return a.arrival_time < b.arrival_time;
                  return a.name < b.name;
              });

    const int n = (int)processes.size();
    std::vector<int> remaining(n);
    for (int i = 0; i < n; ++i) remaining[i] = processes[i].duration;

    int time = 0, finished = 0;
    int running = -1;

    // Vetores do Gantt (vamos estender o último segmento enquanto o mesmo processo continuar)
    std::vector<std::string> exec_names;
    std::vector<int>         start_times;
    std::vector<int>         end_times;

    auto choose = [&](int t)->int {
        if (algorithm == "FIFO" || algorithm == "fifo") {
            return pick_next_fifo(running, t, remaining, processes);
        } else if (algorithm == "SRTF" || algorithm == "srtf") {
            return pick_next_srtf(running, t, remaining, processes);
        } else if (algorithm == "PRIOP" || algorithm == "priop" || algorithm == "PRIOp") {
            return pick_next_priop(running, t, remaining, processes);
        } else {
            // caso desconhecido: não escala ninguém
            return -1;
        }
    };

    // Loop até tudo terminar
    while (finished < n) {
        // escolhe quem vai rodar neste tick
        int next = choose(time);

        // se mudou o processo, inicia novo segmento no Gantt
        if (next != running) {
            running = next;
            if (running >= 0) {
                exec_names.push_back(processes[running].name);
                start_times.push_back(time);
                end_times.push_back(time);
            }
        }

        // imprime status no console
        print_tick_state(time, running, remaining, processes);

        // executa 1 tick
        if (running >= 0) {
            remaining[running]--;
            // estende o segmento atual no Gantt
            end_times.back() = time + 1;

            if (remaining[running] == 0) {
                finished++;
            }
        }

        // salva o Gantt parcial (sobrescreve o mesmo arquivo)
        save_gantt_svg("gantt.svg", exec_names, start_times, end_times, processes);

        // pressione Enter para avançar
        std::cout << "Pressione ENTER para o proximo tick (ou 'q' e ENTER para sair)...";
        std::string line;
        if (!std::getline(std::cin, line)) break;
        if (!line.empty() && (line == "q" || line == "Q")) break;

        // avança o tempo
        time++;
    }

    // Ao final, garante que o arquivo reflita tudo
    save_gantt_svg("gantt.svg", exec_names, start_times, end_times, processes);
    std::cout << "\n[OK] Execucao passo-a-passo encerrada. Arquivo final: " << "gantt.svg" << "\n";
}
