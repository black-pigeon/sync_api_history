module prbs_seq_checker_IQ(
    input wire          clk,
    input wire          reset_n,
    input wire          check_start,
    input wire          data_valid,
    input wire [11:0]   prbs_data_i,
    input wire [11:0]   prbs_data_q,
    output reg [1:0]    check_status ,
    output reg [16:0]   matched_counter
);

wire [ 11:0] prbs_data_qv;
assign prbs_data_qv = {prbs_data_q[0], prbs_data_q[1], prbs_data_q[2], prbs_data_q[3], prbs_data_q[4], prbs_data_q[5],
                      prbs_data_q[6], prbs_data_q[7], prbs_data_q[8], prbs_data_q[9], prbs_data_q[10], prbs_data_q[11]};

reg [15:0] prbs_seq_i;
reg [11:0] data_i_temp1;
reg [11:0] data_i_temp2;
reg [11:0] data_i_temp3;
reg [11:0] data_i_temp4;
reg [11:0] data_i_temp5;

reg [15:0] prbs_seq_q;        
reg [11:0] data_q_temp1;
reg [11:0] data_q_temp2;
reg [11:0] data_q_temp3;
reg [11:0] data_q_temp4;
reg [11:0] data_q_temp5;

localparam S_WAIT    = 2'b00;
localparam S_RUNNING = 2'b01;
localparam S_ERROR   = 2'b10;
localparam S_OK      = 2'b11;

reg [ 16:0] input_couunter;
wire check_running;
reg check_error;
reg check_finish;

assign check_running = (check_error | check_finish) ? 1'b0 : input_couunter >= 17'h5 ? 1'b1 : 1'b0;

always @(posedge clk or negedge reset_n) begin
    if (!reset_n) begin
        check_status <= S_WAIT;
    end else begin
        if(check_running) begin
            check_status <= S_RUNNING;
        end else if(check_error) begin
            check_status <= S_ERROR;
        end else if (check_finish) begin
            check_status <= S_OK;
        end else begin
            check_status <= S_WAIT;
        end
    end
end

always @(posedge clk or negedge reset_n) begin
    if (!reset_n) begin
        input_couunter <= 0;
        data_i_temp1 <= 12'h000;
        data_i_temp2 <= 12'h000;
        data_i_temp3 <= 12'h000;
        data_i_temp4 <= 12'h000;
        data_i_temp5 <= 12'h000;

        data_q_temp1 <= 12'h000;
        data_q_temp2 <= 12'h000;
        data_q_temp3 <= 12'h000;
        data_q_temp4 <= 12'h000;
        data_q_temp5 <= 12'h000;
    end else begin
        if (check_start == 1'b0) begin
            input_couunter <= 0;
            data_i_temp1 <= 12'h000;
            data_i_temp2 <= 12'h000;
            data_i_temp3 <= 12'h000;
            data_i_temp4 <= 12'h000;
            data_i_temp5 <= 12'h000;

            data_q_temp1 <= 12'h000;
            data_q_temp2 <= 12'h000;
            data_q_temp3 <= 12'h000;
            data_q_temp4 <= 12'h000;
            data_q_temp5 <= 12'h000;
        end else if (check_start == 1'b1 && data_valid == 1'b1) begin
            input_couunter<= input_couunter + 16'h1;
            data_i_temp1 <= prbs_data_i;
            data_i_temp2 <= data_i_temp1;
            data_i_temp3 <= data_i_temp2;
            data_i_temp4 <= data_i_temp3;
            data_i_temp5 <= data_i_temp4;

            data_q_temp1 <= prbs_data_qv;
            data_q_temp2 <= data_q_temp1;
            data_q_temp3 <= data_q_temp2;
            data_q_temp4 <= data_q_temp3;
            data_q_temp5 <= data_q_temp4;
        end else begin
            input_couunter <= input_couunter;
            data_i_temp1 <= data_i_temp1;
            data_i_temp2 <= data_i_temp2;
            data_i_temp3 <= data_i_temp3; 
            data_i_temp4 <= data_i_temp4;
            data_i_temp5 <= data_i_temp5;

            data_q_temp1 <= data_q_temp1;
            data_q_temp2 <= data_q_temp2;
            data_q_temp3 <= data_q_temp3;
            data_q_temp4 <= data_q_temp4;
            data_q_temp5 <= data_q_temp5;
        end
    end
end

always @(posedge clk or negedge reset_n) begin
    if (!reset_n) begin
        prbs_seq_i <= 0;
        prbs_seq_q <= 0;
    end else begin
        if (input_couunter < 17'h4) begin
            prbs_seq_i <= 0;
            prbs_seq_q <= 0;
        end else if (input_couunter == 17'h4) begin
            prbs_seq_q <= {prbs_data_qv, data_q_temp4 [3:0]};
            prbs_seq_i <= {prbs_data_i[11], data_i_temp1[11], data_i_temp2[11],data_i_temp3[11], data_i_temp4};
        end else if (data_valid == 1'b1) begin
            prbs_seq_i <= {prbs_seq_i[0] ^ prbs_seq_i[1] ^ prbs_seq_i[2] ^ prbs_seq_i[3] ^ prbs_seq_i[4] ^ prbs_seq_i[5]
                          ^ prbs_seq_i[6] ^ prbs_seq_i[7] ^ prbs_seq_i[8]^ prbs_seq_i[9]^ prbs_seq_i[10]^ prbs_seq_i[11]
                          ^ prbs_seq_i[13] ^ prbs_seq_i[14], prbs_seq_i[15:1]};
            prbs_seq_q <= {prbs_seq_q[0] ^ prbs_seq_q[1] ^ prbs_seq_q[2] ^ prbs_seq_q[3] ^ prbs_seq_q[4] ^ prbs_seq_q[5]
                         ^ prbs_seq_q[6] ^ prbs_seq_q[7] ^ prbs_seq_q[8] ^ prbs_seq_q[9] ^ prbs_seq_q[10] ^ prbs_seq_q[11]
                         ^ prbs_seq_q[13] ^ prbs_seq_q[14], prbs_seq_q[15:1]};
        end else begin
            prbs_seq_i <= prbs_seq_i;
            prbs_seq_q <= prbs_seq_q;
        end
    end
end

always @(posedge clk or negedge reset_n) begin
    if (!reset_n) begin
        matched_counter <= 17 'h0;
        check_error <= 0;
    end else begin
        if(check_running) begin
            if(prbs_seq_i[11:0] == data_i_temp5 && prbs_seq_q[11:0] == data_q_temp5 ) begin
                if (data_valid == 1'b1)
                    matched_counter <= matched_counter + 1;
                else
                    matched_counter <= matched_counter;
            end else begin
                check_error <= 1;
            end
        end else if (check_start == 1'b1) begin
            check_error <= check_error;
            matched_counter <= matched_counter;
        end else begin
            check_error <= 1'b0 ;
            matched_counter <= 16'h0;
        end
    end
end

always @(posedge clk or negedge reset_n) begin
    if (!reset_n) begin
        check_finish <= 1'b0;
    end else begin
        if(matched_counter >= 17'd65534) begin
            check_finish <= 1'b1;
        end else if ( check_start == 1'b1) begin
            check_finish <= check_finish;
        end else begin
            check_finish <= 1'b0;
        end
    end
end

endmodule






