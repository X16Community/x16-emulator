/*

						Extracted from original single fake6502.c file

*/

//
//          65C02 changes.
//
//          ind         absolute indirect
//
//                      A 6502 has a bug whereby if you jmp ($12FF) it reads the address from
//                      $12FF and $1200. This has been fixed in the 65C02.
//
static void imp() { //implied
    clockticks6502++;
}

static void imp8() { // brk / cop / wdm & some 65C02 NOPs
    // clockticks6502 is incremented by reading the signature byte
}

static void acc() { //accumulator
    clockticks6502++;
}

static void imm8() { //immediate, 8bit
    ea = addr_with_k(regs.pc++);
}

static void immm() { //immediate, 16bit if M = 0
    ea = addr_with_k(regs.pc++);

    if (memory_16bit()) {
        regs.pc++;
    }
}

static void immx() { //immediate, 16bit if X = 0
    ea = addr_with_k(regs.pc++);

    if (index_16bit()) {
        regs.pc++;
    }
}

static void imm16() {
    ea = addr_with_k(regs.pc);
    regs.pc += 2;
}

static void _zp_with_offset(uint16_t offset) {
    uint16_t imm_value = (uint16_t) tick_read6502((uint16_t)regs.pc++, regs.k);

    if (regs.dp & 0x00FF) {
        clockticks6502++;
    }

    ea = direct_page_add(imm_value + offset);
}

static void _zp_long_with_offset(uint16_t offset) {
    // [dp] and [dp],Y have the same cycle layout, so they can share this function
    uint16_t eahelp;
    eahelp = (uint16_t)tick_read6502(regs.pc++, regs.k);

    if (regs.dp & 0x00FF) {
        clockticks6502++;
    }

    ea = (uint32_t)tick_read6502(direct_page_add(eahelp), 0);
    ea |= ((uint32_t)tick_read6502(direct_page_add(eahelp + 1), 0) << 8);
    ea |= ((uint32_t)tick_read6502(direct_page_add(eahelp + 2), 0) << 16);
    ea = mask_long_addr(ea + offset);
}

static void zp() { //zero-page
    _zp_with_offset(0);
}

static void zpx() { //zero-page,X
    _zp_with_offset(regs.x);
    clockticks6502++; // add cycle for add .X
}

static void zpy() { //zero-page,Y
    _zp_with_offset(regs.y);
    clockticks6502++; // add cycle for add .Y
}

static void rel() { //relative for branch ops (8-bit immediate value, sign-extended)
    reladdr = (uint16_t)tick_read6502(regs.pc++, regs.k);
    if (reladdr & 0x80) reladdr |= 0xFF00;
}

static void rel16() { //relative for PER and BRL (16-bit immediate value)
    reladdr = (uint16_t)tick_read6502(regs.pc++, regs.k);
    reladdr |= ((uint16_t)tick_read6502(regs.pc++, regs.k) << 8);
    clockticks6502++; // add cycle for adding to PC
}

static void abso() { //absolute
    uint16_t addr = tick_read6502(regs.pc++, regs.k);
    addr |= ((uint16_t)tick_read6502(regs.pc++, regs.k) << 8);
    ea = addr_with_db(addr);
}

static void absl() { // absolute long
    if (opcode == 0x22) return; // JSL interleaves reads with pushes, handled in jsl()
    ea = tick_read6502(regs.pc++, regs.k);
    ea |= (uint32_t)tick_read6502(regs.pc++, regs.k) << 8;
    ea |= (uint32_t)tick_read6502(regs.pc++, regs.k) << 16;
}

static void absx() { //absolute,X
    uint16_t startpage;
    uint16_t addr = tick_read6502(regs.pc, regs.k);
    addr |= (uint16_t)tick_read6502(regs.pc+1, regs.k) << 8;
    ea = addr_with_db(addr);
    startpage = ea & 0xFF00;
    ea = mask_long_addr(ea + regs.x);

    if (regs.is65c816 && is_RMW(opcode)) {
        penaltyaddr = 1;
    }
    else if (!regs.is65c816 && (opcode == 0xDE /* dec */ || opcode == 0xFE /* inc */)) {
        // despite what it says in Eyes & Lichty, the 65C02 takes a cycle penalty for inc abs,X and
        // dec abs,X even if there's no page crossed
        penaltyaddr = 1;
    }
    else if (index_16bit() || startpage != (ea & 0xFF00)) { //one cycle penalty for page-crossing or 16-bit index on some opcodes
        penaltyaddr = 1;
    }

    regs.pc += 2;
}

static void abslx() { // absolute long, X
    ea = (uint32_t)tick_read6502(regs.pc, regs.k);
    ea |= ((uint32_t)tick_read6502(regs.pc+1, regs.k) << 8);
    ea |= ((uint32_t)tick_read6502(regs.pc+2, regs.k) << 16);
    ea = mask_long_addr(ea + regs.x);

    regs.pc += 3;
}

static void absy() { //absolute,Y
    uint16_t startpage;
    uint16_t addr = (uint16_t)tick_read6502(regs.pc, regs.k);
    addr |= ((uint16_t)tick_read6502(regs.pc+1, regs.k) << 8);
    ea = addr_with_db(addr);
    startpage = ea & 0xFF00;
    ea = mask_long_addr(ea + regs.y);

    if (index_16bit() || startpage != (ea & 0xFF00)) { //one cycle penlty for page-crossing or 16-bit index on some opcodes
        penaltyaddr = 1;
    }

    regs.pc += 2;
}

static void ind() { //indirect - used for jmp, which assumes the pointer is in bank 0!
    uint16_t eahelp, eahelp2;
    eahelp = (uint16_t)tick_read6502(regs.pc, regs.k);
    eahelp |= ((uint16_t)tick_read6502(regs.pc+1, regs.k) << 8);
    //
    //      The 6502 page boundary wraparound bug does not occur on a 65C02.
    //
    //eahelp2 = (eahelp & 0xFF00) | ((eahelp + 1) & 0x00FF); //replicate 6502 page-boundary wraparound bug

    // It's not documented where this extra 65C02 cycle goes, but empirical testing shows it goes
    // here. Perhaps it's internally implemented as JMP (ABS,X) with X forced to 0.
    if (!regs.is65c816) clockticks6502++;

    eahelp2 = (eahelp+1) & 0xFFFF;
    ea = (uint16_t)tick_read6502(eahelp, 0);
    ea |= ((uint16_t)tick_read6502(eahelp2, 0) << 8);

    regs.pc += 2;
}

static void aindl() { // [addr]    uint16_t eahelp, eahelp2;
    uint16_t eahelp, eahelp2;
    eahelp = (uint16_t)tick_read6502(regs.pc, regs.k);
    eahelp |= ((uint16_t)tick_read6502(regs.pc+1, regs.k) << 8);
    eahelp2 = (eahelp+1) & 0xFFFF;
    ea = (uint32_t)tick_read6502(eahelp, 0);
    ea |= ((uint32_t)tick_read6502(eahelp2, 0) << 8);
    ea |= ((uint16_t)tick_read6502((eahelp2 + 1) & 0xFFFF, 0) << 16);
    regs.pc += 2;
}

static void ind0() { // (zp)
    uint16_t eahelp;
    eahelp = (uint16_t)tick_read6502(regs.pc++, regs.k);

    if (regs.dp & 0x00FF) {
        clockticks6502++;
    }

    ea = (uint16_t)tick_read6502(direct_page_add(eahelp), 0);
    ea |= ((uint16_t)tick_read6502(direct_page_add(eahelp + 1), 0) << 8);
}

static void indl0() { // [dp]
    _zp_long_with_offset(0);
}

static void indx() { // (indirect,X)
    uint16_t eahelp;
    eahelp = (uint16_t)tick_read6502(regs.pc++, regs.k) + regs.x;

    clockticks6502++; // 1 cycle to add .X
    if (regs.dp & 0x00FF) {
        clockticks6502++;
    }

    ea = (uint16_t)tick_read6502(direct_page_add(eahelp), 0);
    ea |= ((uint16_t)tick_read6502(direct_page_add(eahelp + 1), 0) << 8);
}

static void indy() { // (indirect),Y
    uint16_t eahelp, startpage;
    eahelp = (uint16_t)tick_read6502(regs.pc++, regs.k);

    if (regs.dp & 0x00FF) {
        clockticks6502++;
    }

    ea = (uint16_t)tick_read6502(direct_page_add(eahelp), 0);
    ea |= ((uint16_t)tick_read6502(direct_page_add(eahelp + 1), 0) << 8);
    startpage = ea & 0xFF00;
    ea += regs.y;

    if (index_16bit() || startpage != (ea & 0xFF00)) { //one cycle penlty for page-crossing or 16-bit index on some opcodes
        penaltyaddr = 1;
    }
}

static void indly() { // [dp],Y
    _zp_long_with_offset(regs.y);
}

static void ind0p() { // (zp) used by PEI, which doesn't do wraparound calculations
    uint16_t eahelp;
    eahelp = (uint16_t)tick_read6502(regs.pc++, regs.k);
    if (regs.dp & 0x00FF) {
        clockticks6502++;
    }
    ea = (uint16_t)tick_read6502(regs.dp + eahelp, 0);
    ea |= ((uint16_t)tick_read6502(regs.dp + eahelp + 1, 0) << 8);
}

static void zprel() { // zero-page, relative for branch ops (8-bit immediatel value, sign-extended) - only used for the 65C02's Rockwell extensions
    // implemented in the instructions because the value has to be read from zp and compared before the reladdr is read
}

static void sr() { // absolute,S
    ea = regs.sp + (uint16_t)tick_read6502(regs.pc++, regs.k);
    clockticks6502++; // 1 cycle for adding .S
}

static void sridy() { // (indirect,S),Y
    uint16_t eahelp;
    eahelp = regs.sp + (uint16_t)tick_read6502(regs.pc++, regs.k);
    clockticks6502++; // 1 cycle for adding .S
    ea = (uint16_t)tick_read6502(eahelp, 0);
    ea |= ((uint16_t)tick_read6502(eahelp + 1, 0) << 8);
    ea += (uint16_t)regs.y;
    clockticks6502++; // 1 cycle for adding .Y
}

static void bmv() { // block move
    uint8_t dest = tick_read6502(regs.pc++, regs.k);
    ea = (tick_read6502(regs.pc++, regs.k) << 8) | dest;
}
