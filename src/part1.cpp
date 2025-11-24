#include <iostream>
#include <cstdint>
#include <variant>
#include <string>

enum { 
    VALUE_NULL = 0,
    VALUE_INT32 = 1,
    VALUE_VARCHAR = 2
};


struct varchar_idx{
    std::uint64_t entry;
    
    enum BitShifts {
        SHIFT_TABLE_ID = 0,
        SHIFT_COL_ID = 16,
        SHIFT_PAGE_IDX = 32,
        SHIFT_POSITION = 48
    };
    
    static constexpr uint64_t fullBit16 = (1U << 16) - 1; 
    
    // Constructor - default
    varchar_idx() : entry(0) {}
    
    // Constructor - create from components
    varchar_idx(uint16_t table_id, uint16_t col_id, uint16_t page_idx, uint16_t position) {
        entry = (static_cast<uint64_t>(table_id) << SHIFT_TABLE_ID) |
                (static_cast<uint64_t>(col_id) << SHIFT_COL_ID) |
                (static_cast<uint64_t>(page_idx) << SHIFT_PAGE_IDX) |
                (static_cast<uint64_t>(position) << SHIFT_POSITION);
    }
    
    // Setters
    void set_table_id(uint16_t table_id) {
        entry = (entry & ~(fullBit16 << SHIFT_TABLE_ID)) | 
                (static_cast<uint64_t>(table_id) << SHIFT_TABLE_ID);
    }
    
    void set_col_id(uint16_t col_id) {
        entry = (entry & ~(fullBit16 << SHIFT_COL_ID)) | 
                (static_cast<uint64_t>(col_id) << SHIFT_COL_ID);
    }
    
    void set_page_idx(uint16_t page_idx) {
        entry = (entry & ~(fullBit16 << SHIFT_PAGE_IDX)) | 
                (static_cast<uint64_t>(page_idx) << SHIFT_PAGE_IDX);
    }
    
    void set_position(uint16_t position) {
        entry = (entry & ~(fullBit16 << SHIFT_POSITION)) | 
                (static_cast<uint64_t>(position) << SHIFT_POSITION);
    }
    
    // Getters
    uint16_t get_table_id() const {
        return static_cast<uint16_t>((entry >> SHIFT_TABLE_ID) & fullBit16);
    }
    
    uint16_t get_col_id() const {
        return static_cast<uint16_t>((entry >> SHIFT_COL_ID) & fullBit16);
    }
    
    uint16_t get_page_idx() const {
        return static_cast<uint16_t>((entry >> SHIFT_PAGE_IDX) & fullBit16);
    }
    
    uint16_t get_position() const {
        return static_cast<uint16_t>((entry >> SHIFT_POSITION) & fullBit16);
    }
};



struct value_t{
    char type;
    union var{
        std::int32_t var_int32;
        varchar_idx var_varchar;
    } data;
};