#include "csv_parser.hpp"

#include <array>
#include <string_view>
#include <charconv>
#include <cstddef>

namespace{
    std::optional<std::size_t> split_fields
    (
        std::string_view line,
        std::array<std::string_view, 5>& fields
    )
    {
        std::size_t count = 0;
        while(true){
            if (count >= fields.size()) {
                return std::nullopt;
            }
            const auto pos = line.find(',');
            if(pos == std::string_view::npos){
                fields[count++] = line;
                return count;
            }
            auto field = line.substr(0, pos);
            fields[count++] = field;
            line.remove_prefix(pos + 1);
        }
    }

    template<typename T>
    bool parse_number(
        std::string_view sv,
        T& value
    )
    {
        const auto [ptr, ec] = std::from_chars(
            sv.data(),
            sv.data() + sv.size(),
            value
        );
        return ec == std::errc{} &&
            ptr == sv.data() + sv.size();
    }
}

std::optional<OrderCommand> parse_command(std::string_view line){
    if (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    std::array<std::string_view, 5> fields;
    const auto count = split_fields(line, fields);
    if(!count.has_value()){
        return std::nullopt;
    }
    if(*count == 2 && fields[0] == "CANCEL"){
        std::uint64_t order_id;
        if(!parse_number(fields[1], order_id)){
            return std::nullopt;
        }
        return OrderCommand{
            CommandType::Cancel,
            Side::Buy,
            order_id,
            0,
            0
        };
    }
    else if(*count == 5 && fields[0] == "ADD"){
        Side side;
        if(fields[1] == "BUY"){
            side = Side::Buy;
        }
        else if(fields[1] == "SELL"){
            side = Side::Sell;
        }
        else{
            return std::nullopt;
        }
        std::uint64_t order_id;
        int price_ticks;
        std::uint64_t quantity;
        if(!parse_number(fields[2] , order_id)){
            return std::nullopt;
        }
        if(!parse_number(fields[3] , price_ticks)){
            return std::nullopt;
        }
        if(!parse_number(fields[4] , quantity)){
            return std::nullopt;
        }
        return OrderCommand{
            CommandType::Add,
            side,
            order_id,
            price_ticks,
            quantity
        };
    }
    else{
        return std::nullopt;
    }
}
