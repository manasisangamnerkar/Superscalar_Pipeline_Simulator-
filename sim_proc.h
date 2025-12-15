#ifndef SIM_PROC_H
#define SIM_PROC_H
#include <inttypes.h>

typedef struct proc_params{
    unsigned long int rob_size;
    unsigned long int iq_size;
    unsigned long int width;
}proc_params;



// ********* INSTRUCTION *************

// instruction stage : enum
enum pipeline_stage {FE_S, DE_S, RN_S, RR_S, DI_S, IS_S, EX_S, WB_S, RT_S};

struct instruction_t{
    int  m_op;
    unsigned long int m_pc;

    int m_inst_rob_tag;

    int  m_dest_arf_index;
    bool m_dest_valid;   //for dest = -1
    int m_dest_rob_tag;

    int  m_src1_arf_index;
    bool m_src1_ready;
    bool m_src1_valid;
    int m_src1_rob_tag;
    bool m_src1_rob_valid;
    bool m_src1_arf_valid;

    int  m_src2_arf_index;
    bool m_src2_ready;
    bool m_src2_valid;
    int  m_src2_rob_tag;
    bool m_src2_rob_valid;
    bool m_src2_arf_valid;

    int m_execution_cycle_latency;
    int m_stage_cycle_count[9];
    int m_stage_start_cycle[9];

    int m_global_index;

    void copy_inst(instruction_t other_inst);
    instruction_t();
};

// ******** RENAME MAP TABLE ************
 struct rmt_entry_t{
    bool m_rmt_valid_bit;
    int m_rmt_rob_tag;

    rmt_entry_t();
};

// ******* ISSUE QUEUE **************
 struct iq_entry_t{
    bool m_iq_valid_bit;
    instruction_t m_iq_instruction;

    iq_entry_t();
};

// ********* REORDER BUFFER ***********
 struct rob_entry_t{
    bool m_rob_valid_bit;
    bool m_rob_ready_bit;
    instruction_t m_rob_instruction;  
    
    rob_entry_t();
};

// **************** PIPELINED REG ****************
 struct pipelined_reg_t{
    int m_width;
    int m_length;
    instruction_t *m_bundle_instructions;

    pipelined_reg_t(int width);
};

struct non_blocking_pipelined_reg_t{
    bool m_valid_bit; 
    instruction_t m_instruction;

    non_blocking_pipelined_reg_t();
};

// ************* MICROPROCESSOR ************
 struct microprocessor_t{
    
    //PROCESSOR PARAMS 
    int m_width;

    //ROB (AOS) 
    int m_rob_size;
    rob_entry_t *m_rob;
    int m_rob_head_ptr;
    int m_rob_tail_ptr;
    int m_rob_entries; 

    //IQ (AOS)
    int m_iq_size;
    iq_entry_t *m_iq;
    
    //RMT (AOS)
    rmt_entry_t m_rmt[67];

    //PIPELINED REG (SOA)
    pipelined_reg_t m_DE;           // Written by FETCH and read by DECODE 
    pipelined_reg_t m_RN;           // Written by DECODE and read by RENAME 
    pipelined_reg_t m_RR;           //Written by RENAME and read by REGISTER READ
    pipelined_reg_t m_DI;           //Written by DISPATCH and read by ISSUE QUEUE 
    non_blocking_pipelined_reg_t *m_execute_list;  // Written by IQ and read by WB. 
    non_blocking_pipelined_reg_t *m_WB; // Written by execute_list and read by RT. 
    microprocessor_t(int width, int rob_size, int iq_size);

    // MICROPROCESSOR FUNCTIONS DECLARATION
    
    //FETCH
    void fetch(FILE *FP);

    //DECODE
    void decode();
    
    //RENAME
    void rename();

    //REGISTER READ
    void register_read();

    //DISPATCH
    void dispatch();

    //ISSUE
    void issue();

    //EXECUTE
    void execute();

    //WRITEBACK
    void writeback();
    
    //RETIRE
    void retire();
    
    //ADVANCE CYCLE 
    bool advance_cycle();

    //ROB HANDLING FUNCTIONS 
    bool helper_rob_full();
    bool helper_rob_empty();
    int helper_rob_empty_spaces();
    void helper_rob_push(instruction_t inst);
    instruction_t helper_rob_pop();

    //IQ HANDLING FUNCTIONS 
    int helper_iq_empty_spaces();
    int helper_iq_oldest_ready_instruction();

    //EX HANDLING FUNCTIONS
    int helper_ex_list_empty_index();
    void helper_iq_wakeup(int dest_rob_tag);
    void helper_di_wakeup(int dest_rob_tag);
    void helper_rr_wakeup(int dest_rob_tag);

    //WB HANDLING FUNCTIONS 
    int helper_wb_empty_index();


    //Display 
    void print_poppoed_instruction(instruction_t inst);



};

#endif
