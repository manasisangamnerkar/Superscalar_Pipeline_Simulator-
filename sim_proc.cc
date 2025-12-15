#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>
#include "sim_proc.h"
#include <iostream>

/*  argc holds the number of command line arguments
    argv[] holds the commands themselves

    Example:-
    sim 256 32 4 gcc_trace.txt
    argc = 5
    argv[0] = "sim"
    argv[1] = "256"
    argv[2] = "32"
    ... and so on
*/


/* ***************************************/
/*        SIMULATION GLOBAL COUNTERS     */
/* **************************************/

// global instruction count 
int instruction_global_index = 0;
// simulator clock cycle
int simulator_cycle = 0;

int main (int argc, char* argv[])
{
    FILE *FP;               // File handler
    char *trace_file;       // Variable that holds trace file name;
    proc_params params;       // look at sim_bp.h header file for the the definition of struct proc_params
    // int op_type, dest, src1, src2;  // Variables are read from trace file
    // uint64_t pc; // Variable holds the pc read from input file
    
    if (argc != 5)
    {
        printf("Error: Wrong number of inputs:%d\n", argc-1);
        exit(EXIT_FAILURE);
    }
    
    params.rob_size     = strtoul(argv[1], NULL, 10);
    params.iq_size      = strtoul(argv[2], NULL, 10);
    params.width        = strtoul(argv[3], NULL, 10);
    trace_file          = argv[4];
    // printf("rob_size:%lu "
    //         "iq_size:%lu "
    //         "width:%lu "
    //         "tracefile:%s\n", params.rob_size, params.iq_size, params.width, trace_file);
    // Open trace_file in read mode
    FP = fopen(trace_file, "r");
    if(FP == NULL)
    {
        // Throw error and exit if fopen() failed
        printf("Error: Unable to open file %s\n", trace_file);
        exit(EXIT_FAILURE);
    }
    
    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    //
    // The following loop just tests reading the trace and echoing it back to the screen.
    //
    // Replace this loop with the "do { } while (Advance_Cycle());" loop indicated in the Project 3 spec.
    // Note: fscanf() calls -- to obtain a fetch bundle worth of instructions from the trace -- should be
    // inside the Fetch() function.
    //
    ///////////////////////////////////////////////////////////////////////////////////////////////////////
    //while(fscanf(FP, "%lx %d %d %d %d", &pc, &op_type, &dest, &src1, &src2) != EOF)
    //    printf("%lx %d %d %d %d\n", pc, op_type, dest, src1, src2); //Print to check if inputs have been read correctly

    microprocessor_t microprocessor_obj(params.width, params.rob_size, params.iq_size);
    
    // sample declaration to understand how constructor calls work. 
    // microprocessor_t microprocessor_obj(2, 2, 2);
    
    do{
        microprocessor_obj.retire();
        microprocessor_obj.writeback();
        microprocessor_obj.execute();
        microprocessor_obj.issue();
        microprocessor_obj.dispatch();
        microprocessor_obj.register_read();
        microprocessor_obj.rename();
        microprocessor_obj.decode();
        microprocessor_obj.fetch(FP);
    }while((microprocessor_obj.advance_cycle()));
    

    // simulator result
   	std::cout << "# === Simulator Command ========="; // \n after last instruction already present.
   	printf("\n# ./sim %lu %lu %lu %s", params.rob_size, params.iq_size, params.width, trace_file);
   	std::cout << "\n# === Processor Configuration ===";
	std::cout << "\n# ROB_SIZE 	= " << params.rob_size;
	std::cout << "\n# IQ_SIZE  	= " << params.iq_size;
	std::cout << "\n# WIDTH    	= " << params.width;
	std::cout << "\n# === Simulation Results ========";
	std::cout << "\n# Dynamic Instruction Count      = " << instruction_global_index;
	std::cout << "\n# Cycles                         = " << simulator_cycle; 
	printf("\n# Instructions Per Cycle (IPC)   = %.2f", (float)instruction_global_index/simulator_cycle); 
    
    return 0;
}

/* ****************************** */
/*          FETCH                 */
/* ****************************** */

void microprocessor_t::fetch(FILE *FP){
        /*
            (I) No instructions in trace OR DE is not empty . 
                - DO NOTHING 

            (II) More instructions in trace file AND DE is empty .
                - Fetch upto width number of instructions 
                  from trace file .
        */

        bool DE_empty = (m_DE.m_length == 0) ? true : false;
        int   op,src1, src2, dest;
        unsigned long int pc;

        if(DE_empty){
            for(int i = 0 ; i < m_width ; i++){
                int read_output = fscanf(FP, "%lx %d %d %d %d", &pc, &op, &dest, &src1, &src2);
                if(read_output != EOF){
                    m_DE.m_bundle_instructions[i].m_op = op;
                    m_DE.m_bundle_instructions[i].m_pc = pc;

                    m_DE.m_bundle_instructions[i].m_dest_arf_index = dest;
                    m_DE.m_bundle_instructions[i].m_dest_valid = (dest == -1) ? false : true;
                    m_DE.m_bundle_instructions[i].m_dest_rob_tag = -1;

                    m_DE.m_bundle_instructions[i].m_src1_arf_index = src1;
                    m_DE.m_bundle_instructions[i].m_src1_ready = false;
                    m_DE.m_bundle_instructions[i].m_src1_valid = (src1 == -1) ? false : true;
                    m_DE.m_bundle_instructions[i].m_src1_rob_tag = -1;
                    m_DE.m_bundle_instructions[i].m_src1_rob_valid = false;
                    m_DE.m_bundle_instructions[i].m_src1_arf_valid = false;

                    m_DE.m_bundle_instructions[i].m_src2_arf_index = src2;
                    m_DE.m_bundle_instructions[i].m_src2_ready = false;
                    m_DE.m_bundle_instructions[i].m_src2_valid = (src2 == -1) ? false : true;
                    m_DE.m_bundle_instructions[i].m_src2_rob_tag = -1;
                    m_DE.m_bundle_instructions[i].m_src2_rob_valid = false;
                    m_DE.m_bundle_instructions[i].m_src2_arf_valid = false;

                    m_DE.m_bundle_instructions[i].m_stage_start_cycle[FE_S] = simulator_cycle;
                    m_DE.m_bundle_instructions[i].m_stage_start_cycle[DE_S] = simulator_cycle + 1; 

                    m_DE.m_bundle_instructions[i].m_global_index = instruction_global_index;
                    instruction_global_index++;

                    m_DE.m_length++;

                    if(op == 0){
                        m_DE.m_bundle_instructions[i].m_execution_cycle_latency = 1;
                    }else if(op == 1){
                        m_DE.m_bundle_instructions[i].m_execution_cycle_latency = 2;
                    }else if(op == 2){
                        m_DE.m_bundle_instructions[i].m_execution_cycle_latency = 5;
                    }
                }
                else{
                    break; // break for loop if num_instructions < width 
                }
            }
        }
        else{
            //DO NOTHING 
        } 

}

/* ****************************** */
/*          DECODE                */
/* ****************************** */

void microprocessor_t :: decode(){

            /*
            (I) DE contains decode bundle 
                - RN is not empty 
                    - DO NOTHING 
                
                - RN is empty 
                    - copy bundle instructions from decode to rename.
                    - reset de_bundle_length .
            */

            bool DE_full = (m_DE.m_length != 0) ? true : false ;

            bool RN_empty = (m_RN.m_length == 0) ? true : false ;

            if(DE_full  && RN_empty){
                for(int j = 0 ; j < m_DE.m_length ; j++){
                    m_RN.m_bundle_instructions[j].copy_inst(m_DE.m_bundle_instructions[j]);
                    m_RN.m_bundle_instructions[j].m_stage_start_cycle[RN_S] = simulator_cycle + 1;
                    m_RN.m_length++ ;
                }
                m_DE.m_length = 0;
            }
            else{
                    //DO NOTHING
            }

}

/* ****************************** */
/*          RENAME                */
/* ****************************** */

void microprocessor_t :: rename(){
            /*
                (I) RN contains rename bundle
                    - RR is not empty OR 
                    - ROB doesn't have enough free entries to 
                    accept the entire rename bundle.
                        - DO NOTHING !    

                    - RR is empty AND 
                    - ROB has free entries to accept the entire 
                    rename bundle.
                    - process the rename bundle 
                        - allocate an entry in ROB for each instruction. 
                        - rename it's source registers.
                        - rename it's destination register (if != -1) .
                    - advance RN to RR 

            */

            bool RN_full = (m_RN.m_length != 0) ? true : false ;
            bool RR_empty = (m_RR.m_length == 0) ? true : false ;
            bool ROB_free_entries = (m_RN.m_length <= helper_rob_empty_spaces()) ? true : false ;

            if(RN_full && RR_empty  && ROB_free_entries){
                //process the rename bundle 
                for(int i = 0 ; i < m_RN.m_length ; i++){
                    //rename src1 
                    if(m_RN.m_bundle_instructions[i].m_src1_valid){

                        int src1_arf_index = m_RN.m_bundle_instructions[i].m_src1_arf_index ;
                        if(m_rmt[src1_arf_index].m_rmt_valid_bit){

                            m_RN.m_bundle_instructions[i].m_src1_rob_valid = true ;
                            m_RN.m_bundle_instructions[i].m_src1_rob_tag = m_rmt[src1_arf_index].m_rmt_rob_tag ;
                           
                            // ARF valid is already false by default 
                        }
                        else {
                            m_RN.m_bundle_instructions[i].m_src1_arf_valid = true;
                        }
                    }
                    
                    //rename src2 
                    if(m_RN.m_bundle_instructions[i].m_src2_valid){

                        int src2_arf_index = m_RN.m_bundle_instructions[i].m_src2_arf_index ;
                        if(m_rmt[src2_arf_index].m_rmt_valid_bit){

                            m_RN.m_bundle_instructions[i].m_src2_rob_valid = true ;
                            m_RN.m_bundle_instructions[i].m_src2_rob_tag = m_rmt[src2_arf_index].m_rmt_rob_tag ;
                           
                            // ARF valid is already false by default 
                        }
                        else {
                            m_RN.m_bundle_instructions[i].m_src2_arf_valid = true;
                        }
                    }

                    //rename dst 
                    if(m_RN.m_bundle_instructions[i].m_dest_valid){
                        //assign rob tag 
                        m_RN.m_bundle_instructions[i].m_dest_rob_tag = m_rob_tail_ptr;

                        //update rmt
                        int dest_arf_index = m_RN.m_bundle_instructions[i].m_dest_arf_index;
                        
                        m_rmt[dest_arf_index].m_rmt_valid_bit = true ;
                        m_rmt[dest_arf_index].m_rmt_rob_tag = m_RN.m_bundle_instructions[i].m_dest_rob_tag ;
                    }
                    
                    //allocate an entry in ROB for each instruction
                    m_RN.m_bundle_instructions[i].m_inst_rob_tag = m_rob_tail_ptr;
                    helper_rob_push(m_RN.m_bundle_instructions[i]) ;
                    m_rob[m_RN.m_bundle_instructions[i].m_inst_rob_tag].m_rob_ready_bit = false;
                }

                //copy RN to RR 
                for(int j = 0 ; j < m_RN.m_length ; j++){
                    m_RR.m_bundle_instructions[j].copy_inst(m_RN.m_bundle_instructions[j]);
                    m_RR.m_bundle_instructions[j].m_stage_start_cycle[RR_S] = simulator_cycle + 1;

                    // update ROB timing for RR stage
                    int tag = m_RR.m_bundle_instructions[j].m_inst_rob_tag;
                    m_rob[tag].m_rob_instruction.m_stage_start_cycle[RR_S] = m_RR.m_bundle_instructions[j].m_stage_start_cycle[RR_S];
                    
                    m_RR.m_length++;
                }

                m_RN.m_length = 0;
            }
            else{
                //DO NOTHHING 
            }
}


/* ****************************** */
/*          REGISTER READ         */
/* ****************************** */

void microprocessor_t :: register_read() {

        /*
        (I) RR contains Register Read Bundle 
            - DI not empty 
                - DO NOTHING !
        
            - DI is empty 
                - process read register bundle 
                    - ascertain the readiness of renamed src outputs
                - advance from RR to DI 
        */

        bool RR_full = (m_RR.m_length != 0) ? true : false ; 
        bool DI_empty = (m_DI.m_length == 0) ? true : false ;

        if(RR_full && DI_empty){
           //process regiser read bundle 
            for(int i = 0 ; i < m_RR.m_length ; i++){
                
                //for src1 readiness
                if(m_RR.m_bundle_instructions[i].m_src1_valid){
                    if(m_RR.m_bundle_instructions[i].m_src1_arf_valid){
                        m_RR.m_bundle_instructions[i].m_src1_ready = true;
                    } 
                    else if(m_RR.m_bundle_instructions[i].m_src1_rob_valid){
                        if(m_RR.m_bundle_instructions[i].m_src1_ready == false) {
                            int rob_index = m_RR.m_bundle_instructions[i].m_src1_rob_tag;
                            m_RR.m_bundle_instructions[i].m_src1_ready = m_rob[rob_index].m_rob_ready_bit ;
                        }
                    }
                    else {
                        //forbidden case 
                        printf("Enter forbidden code in RR : %d !!!!" , __LINE__);
                    }
                }
                else{
                    m_RR.m_bundle_instructions[i].m_src1_ready = true ; 
                }

                //for src2 readiness
                if(m_RR.m_bundle_instructions[i].m_src2_valid){
                    if(m_RR.m_bundle_instructions[i].m_src2_arf_valid){
                        m_RR.m_bundle_instructions[i].m_src2_ready = true;
                    } 
                    else if(m_RR.m_bundle_instructions[i].m_src2_rob_valid){

                        if(m_RR.m_bundle_instructions[i].m_src2_ready == false) {
                            int rob_index = m_RR.m_bundle_instructions[i].m_src2_rob_tag;
                            m_RR.m_bundle_instructions[i].m_src2_ready = m_rob[rob_index].m_rob_ready_bit ;
                        }
                    }
                    else {
                        //forbidden case 
                        printf("Enter forbidden code in RR : %d !!!!" , __LINE__);
                    }
                }
                else{
                    m_RR.m_bundle_instructions[i].m_src2_ready = true ; 
                }
            }
            
            //advance RR to DI 
            for(int j = 0 ; j < m_RR.m_length ; j++){
                    m_DI.m_bundle_instructions[j].copy_inst(m_RR.m_bundle_instructions[j]);
                    m_DI.m_bundle_instructions[j].m_stage_start_cycle[DI_S] = simulator_cycle + 1;

                    // update ROB timing for DI stage
                    int tag = m_DI.m_bundle_instructions[j].m_inst_rob_tag;
                    m_rob[tag].m_rob_instruction.m_stage_start_cycle[DI_S] = m_DI.m_bundle_instructions[j].m_stage_start_cycle[DI_S];

                    m_DI.m_length++;
            }
            m_RR.m_length = 0;
        }
        else {
            //DO NOTHING 
        }
}

/* ****************************** */
/*           DISPATCH             */
/* ****************************** */

void microprocessor_t :: dispatch() {

            /*
            (I) DI contains dispatch bundle 
                - #IQ_FREE_ENTIRES < SIZE_OF_DISPATCH_BUNDLE
                    - DO NOTHING 
                
                - #IQ_FREE_ENTRIES > = SIZE_OF_DISPATCH_BUNDLE 
                    - dispatch all instructions from DI to IQ 

            */

            bool DI_full = (m_DI.m_length != 0) ? true : false ;
            bool enough_iq_free_entries = (helper_iq_empty_spaces() >= m_DI.m_length) ? true : false  ;

            if(DI_full && enough_iq_free_entries){
                    int iq_i =0;
                    int di_i = 0;

                    while (di_i <= (m_DI.m_length - 1)){
                        if(m_iq[iq_i].m_iq_valid_bit == false){
                            m_iq[iq_i].m_iq_valid_bit = true ;
                            m_iq[iq_i].m_iq_instruction.copy_inst(m_DI.m_bundle_instructions[di_i]);
                            m_iq[iq_i].m_iq_instruction.m_stage_start_cycle[IS_S] = simulator_cycle + 1;

                            // update ROB timing for IS stage
                            int tag = m_iq[iq_i].m_iq_instruction.m_inst_rob_tag;
                            m_rob[tag].m_rob_instruction.m_stage_start_cycle[IS_S] = m_iq[iq_i].m_iq_instruction.m_stage_start_cycle[IS_S];
                            di_i++;
                        }
                        iq_i++;
                    }

                    m_DI.m_length = 0;
            }
            else {
                //DO NOTHING 
            }
}

/* ****************************** */
/*           ISSUE                */
/* ****************************** */

void microprocessor_t :: issue() {


    /*
		Issue up to WIDTH oldest ready instructions from the IQ. 
		1) Remove the instruction from the IQ.
		2) Add the instruction to the execute_list. 
		3) Set a timer for the instruction in the execute_list that will allow you to model its execution latency.
	*/


    int iq_oldest_ready_index, ex_empty_index;
	int width_count = 0;
	while(width_count < m_width)
	{
		iq_oldest_ready_index = helper_iq_oldest_ready_instruction();
		ex_empty_index = helper_ex_list_empty_index();

		// no oldest ready instruction or no space in ex list
		if(iq_oldest_ready_index == -1 || ex_empty_index == -1)
			break;
		// oldest ready instruction and empty ex list
		else
		{
			// copy instruction to ex list
			m_execute_list[ex_empty_index].m_instruction.copy_inst(m_iq[iq_oldest_ready_index].m_iq_instruction);
			// update valid tag for instruction copied to execute list
			m_execute_list[ex_empty_index].m_valid_bit = true;
			// update start cycle for instruction in ex_list
			m_execute_list[ex_empty_index].m_instruction.m_stage_start_cycle[EX_S] = simulator_cycle + 1;

            // update ROB timing for EX stage
            int tag = m_execute_list[ex_empty_index].m_instruction.m_inst_rob_tag;
            m_rob[tag].m_rob_instruction.m_stage_start_cycle[EX_S] = m_execute_list[ex_empty_index].m_instruction.m_stage_start_cycle[EX_S];

			// invalidate the issue queue entry
			m_iq[iq_oldest_ready_index].m_iq_valid_bit = false;

		}	
		width_count++;
	}
    
}

/* ****************************** */
/*           EXECUTE              */
/* ****************************** */

void microprocessor_t :: execute() {

    /*

        From the execute_list, check for instructions that are finishing execution this cycle :
        1) Remove the instruction from the execute_list.
        2) Add the instruction to WB.
        3) Wakeup dependent instructions (set their source operand ready flags)
            - IQ 
            - DI (the dispatch bundle)
            - RR (the register-read bundle) 

        note: there is no need to check if there will be empty slots in WB because
        every cycle instructions will retire from WB. And in the code WB stage execution
        preempts Execute for the same clock cycle.

	*/

    //Update execute cycles.

    for(int i=0; i<m_width*5; i++)
	{
		if(m_execute_list[i].m_valid_bit == true){
			m_execute_list[i].m_instruction.m_execution_cycle_latency--;
        }
	}

    //Copy EX_LIST to WB. 

    for(int i=0; i<m_width*5; i++)
	{	
		if(m_execute_list[i].m_valid_bit){
			// instruction finishes execution this cycle
			if(m_execute_list[i].m_instruction.m_execution_cycle_latency == 0)
			{
				//dest register exists
				if(m_execute_list[i].m_instruction.m_dest_arf_index >= 0)
				{
					// wakeup dependent instructions
					int dest_rob_tag = m_execute_list[i].m_instruction.m_dest_rob_tag;
					helper_iq_wakeup(dest_rob_tag);
				    helper_di_wakeup(dest_rob_tag);
					helper_rr_wakeup(dest_rob_tag);
				}

				//copy EX List to WB bundle
				int wb_empty_index = helper_wb_empty_index();

				// copy instruction to WB bundle 
				m_WB[wb_empty_index].m_instruction = m_execute_list[i].m_instruction;
				// set the start cycle for WB stage in the WB register
				m_WB[wb_empty_index].m_instruction.m_stage_start_cycle[WB_S] = simulator_cycle + 1;

                // update ROB timing for WB stage
                int tag = m_WB[wb_empty_index].m_instruction.m_inst_rob_tag;
                m_rob[tag].m_rob_instruction.m_stage_start_cycle[WB_S] = m_WB[wb_empty_index].m_instruction.m_stage_start_cycle[WB_S];
				
                // update valid tag of the WB index
				m_WB[wb_empty_index].m_valid_bit = true;
				// invalidate the instruction in execute list
				m_execute_list[i].m_valid_bit = false;
			}
		}
	}
}

/* ****************************** */
/*           WRITEBACK            */
/* ****************************** */

void microprocessor_t :: writeback() {

    /*
	Process the writeback bundle in WB:
		- For each instruction in WB, mark the instruction as ready in its entry in the ROB
	*/
	for(int i=0 ;i<m_width*5; i++)
	{
		if(m_WB[i].m_valid_bit)
		{	
			
			// copy the instruction(destination) rob tag
			int instruction_rob_tag = m_WB[i].m_instruction.m_inst_rob_tag;

			// mark the entry as ready in ROB
			m_rob[instruction_rob_tag].m_rob_ready_bit = true;

			// update the start cycle of ready entry of ROB for Retire stage
			m_rob[instruction_rob_tag].m_rob_instruction.m_stage_start_cycle[RT_S] = simulator_cycle + 1;

			// invalidate the entry in Writeback Register
			m_WB[i].m_valid_bit = false;
		}
	}
    
}

/* ****************************** */
/*           RETIRE               */
/* ****************************** */

void microprocessor_t :: retire() {

    /*Retire up to 
			WIDTH consecutive 
		    ready instructions 
			from the head of the ROB.
	*/

	int width_count	= 0;
	while(width_count < m_width)
	{		
		// ready instruction at rob head
		if(m_rob[m_rob_head_ptr].m_rob_ready_bit == true)
		{
			// remove instruction from ROB
			instruction_t popped_instruction = helper_rob_pop();

			// calculate cycle time
            popped_instruction.m_stage_cycle_count[RT_S] = simulator_cycle - popped_instruction.m_stage_start_cycle[RT_S] + 1;
            popped_instruction.m_stage_cycle_count[WB_S] = popped_instruction.m_stage_start_cycle[RT_S] - popped_instruction.m_stage_start_cycle[WB_S];
            popped_instruction.m_stage_cycle_count[EX_S] = popped_instruction.m_stage_start_cycle[WB_S] - popped_instruction.m_stage_start_cycle[EX_S];
            popped_instruction.m_stage_cycle_count[IS_S] = popped_instruction.m_stage_start_cycle[EX_S] - popped_instruction.m_stage_start_cycle[IS_S];
            popped_instruction.m_stage_cycle_count[DI_S] = popped_instruction.m_stage_start_cycle[IS_S] - popped_instruction.m_stage_start_cycle[DI_S];
            popped_instruction.m_stage_cycle_count[RR_S] = popped_instruction.m_stage_start_cycle[DI_S] - popped_instruction.m_stage_start_cycle[RR_S];
            popped_instruction.m_stage_cycle_count[RN_S] = popped_instruction.m_stage_start_cycle[RR_S] - popped_instruction.m_stage_start_cycle[RN_S];
            popped_instruction.m_stage_cycle_count[DE_S] = popped_instruction.m_stage_start_cycle[RN_S] - popped_instruction.m_stage_start_cycle[DE_S];
            popped_instruction.m_stage_cycle_count[FE_S] = popped_instruction.m_stage_start_cycle[DE_S] - popped_instruction.m_stage_start_cycle[FE_S];
			
			// invalidate rmt 
			int dest_arf_index = popped_instruction.m_dest_arf_index;
			int dest_rob_tag  = popped_instruction.m_dest_rob_tag;

            if(dest_arf_index>=0){
		        if(m_rmt[dest_arf_index].m_rmt_valid_bit)
		        {
			        if(m_rmt[dest_arf_index].m_rmt_rob_tag == dest_rob_tag){
			            m_rmt[dest_arf_index].m_rmt_valid_bit = false;
                    }
		        }
	        }

            
			// print instruction
            if (!((popped_instruction.m_stage_start_cycle[FE_S] == 0) && (popped_instruction.m_stage_cycle_count[FE_S] == 0))) {
            printf("%d fu{%d} src{%d,%d} dst{%d} FE{%d,%d} DE{%d,%d} RN{%d,%d} RR{%d,%d} DI{%d,%d} IS{%d,%d} EX{%d,%d} WB{%d,%d} RT{%d,%d}\n"
            , popped_instruction.m_global_index
            , popped_instruction.m_op
            , popped_instruction.m_src1_arf_index
            , popped_instruction.m_src2_arf_index
            , popped_instruction.m_dest_arf_index
            , popped_instruction.m_stage_start_cycle[FE_S]
            , popped_instruction.m_stage_cycle_count[FE_S]
            , popped_instruction.m_stage_start_cycle[DE_S]
            , popped_instruction.m_stage_cycle_count[DE_S]
            , popped_instruction.m_stage_start_cycle[RN_S]
            , popped_instruction.m_stage_cycle_count[RN_S]
            , popped_instruction.m_stage_start_cycle[RR_S]
            , popped_instruction.m_stage_cycle_count[RR_S]
            , popped_instruction.m_stage_start_cycle[DI_S]
            , popped_instruction.m_stage_cycle_count[DI_S]
            , popped_instruction.m_stage_start_cycle[IS_S]
            , popped_instruction.m_stage_cycle_count[IS_S]
            , popped_instruction.m_stage_start_cycle[EX_S]
            , popped_instruction.m_stage_cycle_count[EX_S]
            , popped_instruction.m_stage_start_cycle[WB_S]
            , popped_instruction.m_stage_cycle_count[WB_S]
            , popped_instruction.m_stage_start_cycle[RT_S]
            , popped_instruction.m_stage_cycle_count[RT_S]
            );
        }
			

		}
		// no ready instruction at rob head
		else
		{		
			break;
		}
		width_count++;
	}
    
}


/* ****************************** */
/*           ADVANCE_CYCLE        */
/* ****************************** */

bool microprocessor_t :: advance_cycle() {
    
    // check pipeline empty 

    bool DE_empty = (m_DE.m_length == 0) ? true : false;

    bool RN_empty = (m_RN.m_length == 0) ? true : false;

    bool RR_empty = (m_RR.m_length == 0) ? true : false;

    bool DI_empty = (m_DI.m_length == 0) ? true : false;


    int iq_free_entries = 0;
    for(int i=0; i<m_iq_size; i++) {
        if(m_iq[i].m_iq_valid_bit == false) {
            iq_free_entries++;
        }
    }
    bool IQ_empty = (iq_free_entries == m_iq_size) ? true : false; 

    int ex_free_entries = 0; 
    for(int i=0; i<m_width*5; i++) {
        if(m_execute_list[i].m_valid_bit == false) {
            ex_free_entries++;
        }
    }
    bool EX_empty = (ex_free_entries == (m_width * 5)) ? true : false;


    int wb_free_entries = 0; 
    for(int i=0; i<m_width*5; i++) {
        if(m_WB[i].m_valid_bit == false) {
            wb_free_entries++;
        }
    }
    bool WB_empty = (wb_free_entries == (m_width * 5)) ? true : false;

    bool ROB_empty = (helper_rob_empty());

    bool pipeline_empty = (DE_empty && RR_empty && RN_empty && DI_empty && IQ_empty && EX_empty && WB_empty && ROB_empty);

    simulator_cycle++;
    // std::cout<<"cycle debug log : " << simulator_cycle <<"\n";
    // if(!DE_empty) { std::cout << "DE \n";}
    // if(!RN_empty) { std::cout << "RN \n";}
    // if(!RR_empty) { std::cout << "RR \n";}
    // if(!DI_empty) { std::cout << "DI \n";}
    // if(!IQ_empty) { std::cout << "IQ \n";}
    // if(!EX_empty) { std::cout << "EX \n";}
    // if(!WB_empty) { std::cout << "WB \n";}
    // if(!ROB_empty) { std::cout << "ROB \n";}
    // std::cout << "Pipeline_empty : " << pipeline_empty << "\n";

    
    return (!pipeline_empty);
}

/* ****************************** */
/*          HELPERS               */
/* ****************************** */

bool microprocessor_t::helper_rob_full() {

    bool full = (m_rob_entries == m_rob_size) ? true : false;
    return full;
}

bool microprocessor_t::helper_rob_empty() {

    bool empty = (m_rob_entries == 0) ? true : false;
    return empty;
}

void microprocessor_t::helper_rob_push(instruction_t inst) {

    if(helper_rob_full() == true) {

        // This is forbidden, because we always call push after calling 
        // empty_spaces function. 

    } else {
        m_rob[m_rob_tail_ptr].m_rob_instruction.copy_inst(inst);
        m_rob_tail_ptr = (m_rob_tail_ptr + 1) % m_rob_size;
        m_rob_entries++;
    }
}

instruction_t microprocessor_t::helper_rob_pop() {

    instruction_t inst;

    if(helper_rob_empty() == true) {
        // This is forbidden, because we always check ready bit of head.
    } else {
        inst.copy_inst(m_rob[m_rob_head_ptr].m_rob_instruction);
        // Reset the ready bit to prevent stale entries when ROB wraps around
        //m_rob[m_rob_head_ptr].m_rob_ready_bit = false;
        m_rob_head_ptr = (m_rob_head_ptr + 1) % m_rob_size;
        m_rob_entries--;
    }

    return inst;
}

int microprocessor_t::helper_rob_empty_spaces() {

    int free_entries = m_rob_size - m_rob_entries;
    return free_entries;
}

void instruction_t::copy_inst(instruction_t other_inst) {
    m_op              = other_inst.m_op;
    m_pc              = other_inst.m_pc;
    m_inst_rob_tag    = other_inst.m_inst_rob_tag;

    m_dest_arf_index  = other_inst.m_dest_arf_index;
    m_dest_valid      = other_inst.m_dest_valid;
    m_dest_rob_tag    = other_inst.m_dest_rob_tag;

    m_src1_arf_index  = other_inst.m_src1_arf_index;
    m_src1_ready      = other_inst.m_src1_ready;
    m_src1_valid      = other_inst.m_src1_valid;
    m_src1_rob_tag    = other_inst.m_src1_rob_tag;
    m_src1_rob_valid  = other_inst.m_src1_rob_valid;
    m_src1_arf_valid  = other_inst.m_src1_arf_valid;

    m_src2_arf_index  = other_inst.m_src2_arf_index;
    m_src2_ready      = other_inst.m_src2_ready;
    m_src2_valid      = other_inst.m_src2_valid;
    m_src2_rob_tag    = other_inst.m_src2_rob_tag;
    m_src2_rob_valid  = other_inst.m_src2_rob_valid;
    m_src2_arf_valid  = other_inst.m_src2_arf_valid;

    m_execution_cycle_latency = other_inst.m_execution_cycle_latency;
    m_global_index            = other_inst.m_global_index;

    for (int i = 0; i < 9; ++i) {
        m_stage_cycle_count[i]  = other_inst.m_stage_cycle_count[i];
        m_stage_start_cycle[i]  = other_inst.m_stage_start_cycle[i];
    }
}

int microprocessor_t::helper_iq_empty_spaces(){
    int count_iq_spaces = 0;
    for(int i = 0 ; i < m_iq_size ; i++){
        if(m_iq[i].m_iq_valid_bit == false){
            count_iq_spaces++;
        }
    }

    return count_iq_spaces;
}

int microprocessor_t::helper_iq_oldest_ready_instruction() {
    
    int iq_index = -1;
	int global_index = -1;

	for(int i=0; i<m_iq_size; i++)
	{	
		// valid iq entry
		if(m_iq[i].m_iq_valid_bit == true)
		{
			// ready instruction 
			if( m_iq[i].m_iq_instruction.m_src1_ready &&
			    m_iq[i].m_iq_instruction.m_src2_ready)
			{
				// check for oldest ready instruction with no entry
				if(global_index == -1)
				{
					global_index = m_iq[i].m_iq_instruction.m_global_index;
					iq_index = i;
				}
				// compare instruction in multiple passes
				else
				{
					if(global_index > m_iq[i].m_iq_instruction.m_global_index)
					{
						global_index = m_iq[i].m_iq_instruction.m_global_index;
						iq_index = i;
					}
				}
			}
		}
	}
	return iq_index;
}

int microprocessor_t::helper_ex_list_empty_index() {

    int ex_list_index = -1;

	for(int i=0; i<m_width*5; i++)
	{
		if(m_execute_list[i].m_valid_bit == false)
		{
			ex_list_index = i;
			break;
		}
	}
	return ex_list_index;

}

int microprocessor_t::helper_wb_empty_index() {
    int index = -1; 

    for(int i=0; i<5*m_width; i++) {
        if(m_WB[i].m_valid_bit == false) {
            index = i; 
            break;
        }
    }

    return index;
}

void microprocessor_t::helper_iq_wakeup(int dest_rob_tag) {

    for(int i=0; i<m_iq_size; i++)
	{
		// source one wake up

		// src one has valid rob tag
		if(m_iq[i].m_iq_instruction.m_src1_rob_valid)
		{
			// wake up when rob tag match
			if(m_iq[i].m_iq_instruction.m_src1_rob_tag == dest_rob_tag)
			{
				m_iq[i].m_iq_instruction.m_src1_ready = true;
			}
		}


		// source two wake up 

		// src two has valid rob tag
		if(m_iq[i].m_iq_instruction.m_src2_rob_valid)
		{
			// wake up when rob tag match
			if(m_iq[i].m_iq_instruction.m_src2_rob_tag== dest_rob_tag)
			{
				m_iq[i].m_iq_instruction.m_src2_ready = true;
			}
		}
	}
}

void microprocessor_t::helper_di_wakeup(int dest_rob_tag) {

    for(int i=0; i<m_DI.m_length; i++)
	{
		// source one wake up

		// src one has valid rob tag
		if(m_DI.m_bundle_instructions[i].m_src1_rob_valid)
		{
			// wake up when rob tag match
			if(m_DI.m_bundle_instructions[i].m_src1_rob_tag == dest_rob_tag)
			{
				m_DI.m_bundle_instructions[i].m_src1_ready = true;
			}
		}


		// source two wake up 

		// src two has valid rob tag
		if(m_DI.m_bundle_instructions[i].m_src2_rob_valid)
		{
			// wake up when rob tag match
			if(m_DI.m_bundle_instructions[i].m_src2_rob_tag== dest_rob_tag)
			{
				m_DI.m_bundle_instructions[i].m_src2_ready = true;
			}
		}
	}
}

void microprocessor_t::helper_rr_wakeup(int dest_rob_tag) {

    for(int i=0; i<m_RR.m_length; i++)
	{
		// source one wake up

		// src one has valid rob tag
		if(m_RR.m_bundle_instructions[i].m_src1_rob_valid)
		{
			// wake up when rob tag match
			if(m_RR.m_bundle_instructions[i].m_src1_rob_tag == dest_rob_tag)
			{
				m_RR.m_bundle_instructions[i].m_src1_ready = true;
			}
		}


		// source two wake up 

		// src two has valid rob tag
		if(m_RR.m_bundle_instructions[i].m_src2_rob_valid)
		{
			// wake up when rob tag match
			if(m_RR.m_bundle_instructions[i].m_src2_rob_tag== dest_rob_tag)
			{
				m_RR.m_bundle_instructions[i].m_src2_ready = true;
			}
		}
	}
}

/* ****************************** */
/*          CONSTRUCTORS          */
/* ****************************** */

instruction_t::instruction_t() {

    // printf("instruction_t constructor\n");

    m_op = -1;
    m_pc = 0; 

    m_inst_rob_tag = -1;

    m_dest_arf_index = -1; 
    m_dest_valid = false; 
    m_dest_rob_tag = -1; 

    m_src1_arf_index = -1; 
    m_src1_ready = false; 
    m_src1_valid = false; 
    m_src1_rob_tag = -1; 
    m_src1_rob_valid = false; 
    m_src1_arf_valid = false; 

    m_src2_arf_index = -1; 
    m_src2_ready = false; 
    m_src2_valid = false; 
    m_src2_rob_tag = -1; 
    m_src2_rob_valid = false; 
    m_src2_arf_valid = false; 

    m_execution_cycle_latency = -1;

    for (int i=0; i<9; i++ ) {
        m_stage_cycle_count[i] = 0;
        m_stage_start_cycle[i] = 0; 
    }
    
}

rmt_entry_t::rmt_entry_t() {
    // printf("rmt_entry_t constructor\n");
    m_rmt_valid_bit = false; 
    m_rmt_rob_tag = -1;
}

iq_entry_t::iq_entry_t() {
    // printf("iq_entry_t constructor\n");
    m_iq_valid_bit = false;     
    // constructor for m_iq_instruction called implicitly.
}

rob_entry_t::rob_entry_t() {
    // printf("rob_entry_t constructor\n");
    m_rob_valid_bit = false; 
    m_rob_ready_bit = false; 
    // constructor for m_rob_instruction called implicitly. 
}

pipelined_reg_t::pipelined_reg_t(int width) {
    // printf("pipelined_reg_t constructor\n");
    m_width = width; 
    m_length = 0; 
    m_bundle_instructions = new instruction_t[width];
    // constructor for each instruction object of bundle called implicitly.
}

non_blocking_pipelined_reg_t::non_blocking_pipelined_reg_t() {
    // printf("non_blocking_pipelined_reg_t constructor\n");
    m_valid_bit = false; 
    // constructor for instruction object called implicitly.

}

microprocessor_t::microprocessor_t(int width, int rob_size, int iq_size) 
: m_DE(width), 
  m_RN(width),
  m_RR(width),
  m_DI(width)
{
    // printf("\nmicroprocessor_t constructor\n");
    m_width = width; 
    m_rob_size = rob_size; 
    m_iq_size = iq_size; 

    m_rob = new rob_entry_t[m_rob_size]; // constructor for rob_entry_t called implicitly. 
    m_rob_head_ptr = 0; // points to first valid entry. 
    m_rob_tail_ptr = 0; // always points to next free entry. 
    m_rob_entries = 0; 
    
    m_iq = new iq_entry_t[m_iq_size]; // constructor for iq_entry_t called implicitly. 

    m_execute_list = new non_blocking_pipelined_reg_t[m_width * 5]; // constructor for each non_blocking_pipelined_reg_t called implicitly. 
    
    m_WB = new non_blocking_pipelined_reg_t[m_width * 5]; // constructor for each non_blocking_pipelined_reg_t called implicitly. 

    // nothing for m_rmt as its static array, rmt_entry_t constructor called implicitly. 

}