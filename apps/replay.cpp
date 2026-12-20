#include "csv_parser.hpp"
#include "matching_engine.hpp"

#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <limits>

namespace {
    constexpr std::size_t kOrderCapacity = 100000;
    struct ReplayStats {
        std::uint64_t commands = 0;
        std::uint64_t accepted = 0;
        std::uint64_t rejected = 0;
        std::uint64_t trades = 0;
        std::uint64_t traded_quantity = 0;
    };
}

int main(int argc, char* argv[]){
    if (argc != 2) {
        std::cerr << "Usage: replay <input.csv>\n";
        return 1;
    }
    std::ifstream input(argv[1]);
    if (!input) {
        std::cerr << "Failed to open input file: " << argv[1] << '\n';
        return 1;
    }
    std::cout.flush();
    if (!std::cout) {
        std::cerr << "Failed to write trade output\n";
        return 1;
    }
    ReplayStats stats;
    MatchingEngine matching_engine(kOrderCapacity);
    std::string line;
    std::size_t line_number = 0;
    std::vector<TradeEvent> trades;
    std::cout<<"maker_id,taker_id,price,quantity\n";
    while (std::getline(input, line)) {
        ++line_number;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }
        if (line_number == 1 && line == "type,side,order_id,price,quantity") {
            continue;
        }
        const auto command = parse_command(line);
        if(!command.has_value()){
            std::cerr << "Parse error at line " << line_number << ": " << line << '\n';
            return 1;
        }
        ++stats.commands;
        if (!matching_engine.process(*command, trades)) {
            ++stats.rejected;
            continue;
        }
        ++stats.accepted;
        for (const auto& trade: trades) { 
            ++stats.trades;
            if (trade.quantity >std::numeric_limits<std::uint64_t>::max()- stats.traded_quantity) {
                std::cerr << "Traded quantity overflow\n";
                return 1;
            }
            stats.traded_quantity += trade.quantity;
            std::cout<<trade.maker_id<<','
                     <<trade.taker_id<<','
                     <<trade.price_ticks<<','
                     <<trade.quantity<<'\n';
        }
    }
    if (input.bad()) {
        std::cerr << "I/O error while reading file: " << argv[1] << '\n';
        return 1;
    }
    std::cerr << "Commands: " << stats.commands << '\n'
              << "Accepted: " << stats.accepted << '\n'
              << "Rejected: " << stats.rejected << '\n'
              << "Trades: " << stats.trades << '\n'
              << "Traded quantity: " << stats.traded_quantity << '\n';
    return 0;
}