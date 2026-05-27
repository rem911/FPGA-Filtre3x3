// =============================================================================
// MyIP_filtre3x3.v
// IP Verilog — Filtre de convolution 3x3 sur image N&B
// Interface : Avalon Memory Mapped Slave
//
// Projet : IE.2409 MicroProjets — ISEP 2026
// Carte  : DE1-SoC (Cyclone V 5CSXFC6D6F31C6)
// =============================================================================
//
// REGISTRES :
//   Adresse 0x0 (R)    : VERSION (0xDE10_F301)
//   Adresse 0x1 (R)    : Résultat pixel filtré [7:0]
//   Adresses 0x1-0x9(W): Coefficients Q4.8 (13 bits signés)
//   Adresse 0xA (W)    : Chargement pixel : [11:8]=index, [7:0]=valeur
//   Adresse 0xB (W)    : Trigger calcul
//
// MACHINE À ÉTATS :
//   États 0-3  : Gestion transactions Avalon
//   États 4-12 : Calcul 9 multiplications séquentielles
//   État 13    : Décalage >>8 (Q4.8) + saturation + mise à jour résultat
//
// FORMAT VIRGULE FIXE Q4.8 :
//   13 bits signés : 1 bit signe + 4 bits entier + 8 bits fraction
//   Conversion : coef_fixe = round(coef_flottant × 256)
// =============================================================================

module MyIP_filtre3x3 (
    input             Resetn,       // Reset actif bas
    input             clock_clk,    // Horloge système
    input             Cpu_ChipSel,  // Chip select Avalon
    input             Cpu_Readp,    // Read Avalon
    input             Cpu_Writp,    // Write Avalon
    input      [3:0]  Cpu_Addrs,    // Adresse registre
    input      [31:0] Cpu_DataWr,   // Données en écriture
    output     [31:0] Cpu_DataRd    // Données en lecture
);

    // =========================================================================
    // Constantes
    // =========================================================================
    localparam VERSION = 32'hDE10_F301;

    // =========================================================================
    // Registres internes
    // =========================================================================
    reg [31:0]        DataOut;      // Registre de sortie Avalon
    reg [3:0]         state;        // État de la machine à états

    // 9 coefficients Q4.8 signés (13 bits)
    // Filtre de netteté : {0,-1,0, -1,5,-1, 0,-1,0}
    reg signed [12:0] Coef [0:8];

    // 9 pixels d'entrée (fenêtre 3×3, 8 bits chacun)
    reg        [7:0]  Pix  [0:8];

    // Accumulateur : 8+13=21 bits produit, +4 bits accumulation = 25 bits
    reg signed [24:0] Acc;

    // Résultat final saturé sur 8 bits
    reg        [7:0]  Result;

    integer k;

    // =========================================================================
    // Sortie Avalon
    // =========================================================================
    assign Cpu_DataRd = DataOut;

    // =========================================================================
    // Machine à états principale (synchrone, reset actif bas)
    // =========================================================================
    always @(posedge clock_clk) begin
        if (!Resetn) begin
            // Initialisation au reset
            DataOut <= 32'd0;
            state   <= 4'd0;
            Acc     <= 25'sd0;
            Result  <= 8'd0;
            for (k = 0; k < 9; k = k + 1) begin
                Coef[k] <= 13'sd0;
                Pix[k]  <= 8'd0;
            end
        end
        else begin
            case (state)

            // -----------------------------------------------------------------
            // État 0 : Initialisation
            // -----------------------------------------------------------------
            4'd0: state <= 4'd1;

            // -----------------------------------------------------------------
            // État 1 : Attente d'un accès CPU (read ou write)
            // -----------------------------------------------------------------
            4'd1: begin
                if (Cpu_ChipSel && Cpu_Readp) begin
                    // --- Lecture ---
                    case (Cpu_Addrs)
                        4'd0:    DataOut <= VERSION;
                        4'd1:    DataOut <= {24'd0, Result};
                        default: DataOut <= 32'hDEAD_BEEF;
                    endcase
                    state <= 4'd2;
                end
                else if (Cpu_ChipSel && Cpu_Writp) begin
                    // --- Écriture ---
                    if (Cpu_Addrs >= 4'd1 && Cpu_Addrs <= 4'd9) begin
                        // Adresses 1-9 : coefficients Q4.8
                        Coef[Cpu_Addrs - 4'd1] <= Cpu_DataWr[12:0];
                        state <= 4'd2;
                    end
                    else if (Cpu_Addrs == 4'd10) begin
                        // Adresse 10 : chargement d'un pixel
                        // [11:8] = index (0-8), [7:0] = valeur pixel
                        Pix[Cpu_DataWr[11:8]] <= Cpu_DataWr[7:0];
                        state <= 4'd2;
                    end
                    else if (Cpu_Addrs == 4'd11) begin
                        // Adresse 11 : trigger — lancer le calcul
                        state <= 4'd4;
                    end
                    else begin
                        state <= 4'd2;
                    end
                end
                // Sinon : attente (state reste à 1)
            end

            // -----------------------------------------------------------------
            // États 2-3 : Fin de transaction Avalon (handshake)
            // -----------------------------------------------------------------
            4'd2: state <= 4'd3;
            4'd3: if (!Cpu_ChipSel && !Cpu_Readp && !Cpu_Writp) state <= 4'd1;

            // -----------------------------------------------------------------
            // États 4-12 : Calcul de la convolution (9 multiplications)
            // Acc += Pix[i] * Coef[i] pour i = 0..8
            // -----------------------------------------------------------------
            4'd4:  begin Acc <=                    $signed({1'b0, Pix[0]}) * Coef[0]; state <= 4'd5;  end
            4'd5:  begin Acc <= Acc + $signed({1'b0, Pix[1]}) * Coef[1]; state <= 4'd6;  end
            4'd6:  begin Acc <= Acc + $signed({1'b0, Pix[2]}) * Coef[2]; state <= 4'd7;  end
            4'd7:  begin Acc <= Acc + $signed({1'b0, Pix[3]}) * Coef[3]; state <= 4'd8;  end
            4'd8:  begin Acc <= Acc + $signed({1'b0, Pix[4]}) * Coef[4]; state <= 4'd9;  end
            4'd9:  begin Acc <= Acc + $signed({1'b0, Pix[5]}) * Coef[5]; state <= 4'd10; end
            4'd10: begin Acc <= Acc + $signed({1'b0, Pix[6]}) * Coef[6]; state <= 4'd11; end
            4'd11: begin Acc <= Acc + $signed({1'b0, Pix[7]}) * Coef[7]; state <= 4'd12; end
            4'd12: begin Acc <= Acc + $signed({1'b0, Pix[8]}) * Coef[8]; state <= 4'd13; end

            // -----------------------------------------------------------------
            // État 13 : Décalage arithmétique >>8 + saturation [0, 255]
            // Le décalage >>8 annule le facteur 2^8 du format Q4.8
            // -----------------------------------------------------------------
            4'd13: begin
                if (Acc[24]) begin
                    // Résultat négatif → 0
                    Result <= 8'd0;
                end
                else if (Acc > 25'sd65280) begin
                    // Résultat > 255*256 → saturation à 255
                    Result <= 8'd255;
                end
                else begin
                    // Décalage de 8 bits (bits [15:8] = valeur pixel)
                    Result <= Acc[15:8];
                end
                DataOut <= {24'd0, Result};
                state   <= 4'd1;
            end

            default: state <= 4'd0;

            endcase
        end
    end

endmodule

// =============================================================================
// Utilisation typique depuis le C (NIOS2) :
//
//   #define MYIP_BASE  0x04000000
//   volatile int* MyIP = (volatile int*) MYIP_BASE;
//   #define Q48(x)     ((int)((x) * 256.0f) & 0x1FFF)
//
//   // 1. Charger les coefficients (une seule fois)
//   float Kf[9] = {0,-1,0, -1,5,-1, 0,-1,0};
//   for (i=0; i<9; i++) MyIP[i+1] = Q48(Kf[i]);
//
//   // 2. Pour chaque pixel : charger la fenêtre 3×3
//   for (i=0; i<9; i++) MyIP[10] = (i << 8) | p[i];
//
//   // 3. Déclencher et lire le résultat
//   MyIP[11] = 1;
//   volatile int dummy = MyIP[0];  // sync
//   pixel_filtre = MyIP[1] & 0xFF;
// =============================================================================
