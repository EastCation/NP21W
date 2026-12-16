/* Shared IA32 register dump and Windows panic dump implementation.
 * Included by debugsub.c or debugsub386.c, not a separate compilation unit.
 */
#ifndef DEBUGSUB_IA32_H
#define DEBUGSUB_IA32_H

#include <stdarg.h>
#include "np2ver.h"

static BOOL debugsub_write_text(FILEH fh, const char *format, ...) {
	char work[1024];
	int len;
	va_list ap;

	va_start(ap, format);
	len = vsnprintf(work, sizeof(work), format, ap);
	va_end(ap);
	if (len < 0 || (size_t)len >= sizeof(work)) {
		return FALSE;
	}
	return !len || file_write(fh, work, (UINT)len) == (UINT)len;
}

static BOOL debugsub_write_desc(FILEH fh, const char *name, UINT16 selector,
								const descriptor_t *sd) {
	return debugsub_write_text(fh,
		"%s=%04x base=%08x limit=%08x V=%u P=%u type=%x S=%u DPL=%u RPL=%u D=%u flags=%02x"
		" C=%u G=%u WR=%u EC=%u" CRLITERAL,
		name, selector, sd->u.seg.segbase, sd->u.seg.limit,
		sd->valid, sd->p, sd->type, sd->s, sd->dpl, sd->rpl, sd->d, sd->flag,
		sd->u.seg.c, sd->u.seg.g, sd->u.seg.wr, sd->u.seg.ec);
}

static BOOL debugsub_write_ia32_registers(FILEH fh) {
	static const char *const names[CPU_SEGREG_NUM] = {"ES", "CS", "SS", "DS", "FS", "GS"};
	const CPU_STAT *stat = &CPU_STATSAVE.cpu_stat;
	int i;

	if (!debugsub_write_text(fh,
		"EAX=%.8x  EBX=%.8x  ECX=%.8x  EDX=%.8x" CRLITERAL
		"ESP=%.8x  EBP=%.8x  ESI=%.8x  EDI=%.8x" CRLITERAL
		"DS=%.4x  ES=%.4x  SS=%.4x  CS=%.4x  FS=%.4x  GS=%.4x" CRLITERAL
		"EIP=%.8x  PREV_EIP=%.8x  EFLAGS=%.8x" CRLITERAL
		"CR0=%.8x  CR2=%.8x  CR3=%.8x" CRLITERAL
		"GDTR=%.8x:%.4x  IDTR=%.8x:%.4x" CRLITERAL,
		CPU_EAX, CPU_EBX, CPU_ECX, CPU_EDX, CPU_ESP, CPU_EBP, CPU_ESI, CPU_EDI,
		CPU_DS, CPU_ES, CPU_SS, CPU_CS, CPU_FS, CPU_GS,
		CPU_EIP, CPU_PREV_EIP, CPU_EFLAG, CPU_CR0, CPU_CR2, CPU_CR3,
		CPU_GDTR_BASE, CPU_GDTR_LIMIT, CPU_IDTR_BASE, CPU_IDTR_LIMIT)) return FALSE;
	if (!debugsub_write_text(fh,
		"PREV_ESP=%08x  CR1=%08x  CR4=%08x  MXCSR=%08x" CRLITERAL
		"LDTR=%04x(%08x:%08x)  TR=%04x(%08x:%08x)" CRLITERAL
		"DR0=%08x DR1=%08x DR2=%08x DR3=%08x" CRLITERAL
		"DR4=%08x DR5=%08x DR6=%08x DR7=%08x" CRLITERAL,
		CPU_PREV_ESP, CPU_CR1, CPU_CR4, CPU_MXCSR,
		CPU_LDTR, CPU_LDTR_BASE, CPU_LDTR_LIMIT, CPU_TR, CPU_TR_BASE, CPU_TR_LIMIT,
		CPU_DR(0), CPU_DR(1), CPU_DR(2), CPU_DR(3),
		CPU_DR(4), CPU_DR(5), CPU_DR(6), CPU_DR(7))) return FALSE;
	if (!debugsub_write_text(fh, CRLITERAL "[CPU configuration / internal state]" CRLITERAL
		"Version: " NP2VER_CORE CRLITERAL
		"CPU_TYPE=%u FPU_TYPE=%u vendor=%.12s family=%x model=%x stepping=%x brand=%.48s" CRLITERAL
		"CPUID feature EDX=%08x ECX=%08x ext_EDX=%08x ext_ECX=%08x" CRLITERAL
		"CPL=%u IOPL=%u PM=%u PG=%u VM86=%u SS32=%u WP=%u USER=%u" CRLITERAL
		"ADRSMASK=%08x PDE_BASE=%08x IOADDR=%08x IOLIMIT=%04x" CRLITERAL
		"TRAP=%u HLT=%u RESETREQ=%u BACKOUT_SP=%u OVFLAG=%08x BP=%02x BP_EVENT=%02x" CRLITERAL
		"EXCEPTION_DEPTH=%u PREV_EXCEPTION=%02x" CRLITERAL
		"EXTMEMSIZE=%08x REMCLOCK=%d BASECLOCK=%d CLOCK=%u" CRLITERAL,
		CPU_TYPE, i386cpuid.fpu_type, i386cpuid.cpu_vendor, i386cpuid.cpu_family, i386cpuid.cpu_model,
		i386cpuid.cpu_stepping, i386cpuid.cpu_brandstring, i386cpuid.cpu_feature,
		i386cpuid.cpu_feature_ecx, i386cpuid.cpu_feature_ex, i386cpuid.cpu_feature_ex_ecx,
		CPU_STAT_CPL, CPU_STAT_IOPL, stat->protected_mode, stat->paging, stat->vm86,
		stat->ss_32, stat->page_wp, stat->user_mode, stat->adrsmask, stat->pde_base,
		stat->ioaddr, stat->iolimit, stat->trap, stat->hlt, stat->resetreq,
		stat->backout_sp, stat->ovflag, stat->bp, stat->bp_ev, stat->nerror,
		stat->prev_exception, CPU_EXTMEMSIZE, CPU_REMCLOCK, CPU_BASECLOCK, CPU_CLOCK)) return FALSE;
	if (!debugsub_write_text(fh,
		"SYSENTER_CS=%08x%08x SYSENTER_ESP=%08x%08x SYSENTER_EIP=%08x%08x" CRLITERAL,
		(UINT32)(i386msr.reg.ia32_sysenter_cs >> 32), (UINT32)i386msr.reg.ia32_sysenter_cs,
		(UINT32)(i386msr.reg.ia32_sysenter_esp >> 32), (UINT32)i386msr.reg.ia32_sysenter_esp,
		(UINT32)(i386msr.reg.ia32_sysenter_eip >> 32), (UINT32)i386msr.reg.ia32_sysenter_eip)) return FALSE;
#if defined(USE_TSC)
	if (!debugsub_write_text(fh, "TSC=%08x%08x" CRLITERAL,
		(UINT32)(CPU_MSR_TSC >> 32), (UINT32)CPU_MSR_TSC)) return FALSE;
#endif
	if (!debugsub_write_text(fh, CRLITERAL "[Descriptor caches (raw internal fields)]" CRLITERAL)) return FALSE;
	for (i = 0; i < CPU_SEGREG_NUM; i++) {
		if (!debugsub_write_desc(fh, names[i], CPU_REGS_SREG(i), &CPU_STAT_SREG(i))) return FALSE;
	}
	if (!debugsub_write_desc(fh, "LDTR", CPU_LDTR, &CPU_LDTR_DESC) ||
		!debugsub_write_desc(fh, "TR", CPU_TR, &CPU_TR_DESC)) return FALSE;
#if defined(USE_FPU)
	if (!debugsub_write_text(fh, CRLITERAL "[FPU (raw emulator state)]" CRLITERAL
		"CW=%04x SW=%04x TAG=%04x OP=%04x INST=%04x:%08x DATA=%04x:%08x" CRLITERAL
		"TOP=%u PC=%u RC=%u ROUND=%u" CRLITERAL,
		FPU_REGS.control, FPU_REGS.status, FPU_REGS.tag, FPU_REGS.op,
		FPU_REGS.inst.seg, FPU_REGS.inst.offset, FPU_REGS.data.seg, FPU_REGS.data.offset,
		FPU_STAT.top, FPU_STAT.pc, FPU_STAT.rc, (unsigned)FPU_STAT.round)) return FALSE;
#if defined(USE_MMX)
	if (!debugsub_write_text(fh, "MMXENABLE=%u" CRLITERAL, FPU_STAT.mmxenable)) return FALSE;
#endif
	for (i = 0; i < FPU_REG_NUM; i++) {
		const UINT8 *b = FPU_REG(i).b;
		if (!debugsub_write_text(fh, "R%d raw[0..9]=%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x tag=%u" CRLITERAL,
			i, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9],
			(unsigned)FPU_STAT.tag[i])) return FALSE;
#if defined(SUPPORT_FPU_DOSBOX2)
		if (!debugsub_write_text(fh, "  int_valid=%u int_raw=%04x%08x%08x" CRLITERAL,
			FPU_STAT.int_regvalid[i], FPU_STAT.int_reg[i].ul32.m3,
			FPU_STAT.int_reg[i].ul32.m2, FPU_STAT.int_reg[i].ul32.m1)) return FALSE;
#endif
	}
#if defined(USE_SSE)
	if (!debugsub_write_text(fh, CRLITERAL "[SSE]" CRLITERAL)) return FALSE;
	for (i = 0; i < XMM_REG_NUM; i++) {
		const XMM_REG *x = &SSE_XMMREG(i);
		if (!debugsub_write_text(fh, "XMM%d=%08x%08x%08x%08x" CRLITERAL,
			i, x->ul32[3], x->ul32[2], x->ul32[1], x->ul32[0])) return FALSE;
	}
#endif
#endif
	return TRUE;
}

#if defined(_WIN32)
static BOOL debugsub_panic_close(FILEH fh, BOOL ok) {
	if (file_sync(fh) != 0) ok = FALSE;
	if (!CloseHandle(fh)) ok = FALSE;
	return ok;
}

static BOOL debugsub_panic_write_memory(FILEH fh, const UINT8 *data, UINT32 size) {
	UINT chunk;

	if (size && !data) return FALSE;
	while (size) {
		chunk = (UINT)min(size, 0x100000U);
		if (file_write(fh, data, chunk) != chunk) return FALSE;
		data += chunk;
		size -= chunk;
	}
	return TRUE;
}

static BOOL debugsub_panic_write_fullmemory(const OEMCHAR *path) {
	FILEH fh;
	BOOL ok;

	fh = file_create(path);
	if (fh == FILEH_INVALID) return FALSE;
	ok = debugsub_panic_write_memory(fh, mem, 0x110000);
	if (ok && CPU_EXTMEMSIZE > 0x10000) {
		if (CPU_EXTMEM) {
			ok = debugsub_panic_write_memory(fh, CPU_EXTMEM + 0x10000, CPU_EXTMEMSIZE - 0x10000);
		} else {
			ok = FALSE;
		}
	}
	return debugsub_panic_close(fh, ok);
}

void debugsub_panicdump(const char *message) {
	OEMCHAR base[MAX_PATH], dir[MAX_PATH], path[MAX_PATH], notice[MAX_PATH + 128];
	const OEMCHAR *basepath;
	size_t baselen;
	SYSTEMTIME now;
	FILEH fh;
	BOOL ok = TRUE;
	BOOL created = FALSE;
	int i;

	basepath = file_getcd(OEMTEXT(""));
	baselen = OEMSTRLEN(basepath);
	if (baselen + 64 >= NELEMENTS(dir)) {
		MessageBox(NULL, OEMTEXT("Dump path is too long."), OEMTEXT("ia32_panic"), MB_OK | MB_ICONWARNING);
		return;
	}
	memcpy(base, basepath, (baselen + 1) * sizeof(OEMCHAR));
	GetLocalTime(&now);
	for (i = 0; i < 1000; i++) {
		OEMSPRINTF(dir, OEMTEXT("%spanic_%04u%02u%02u_%02u%02u%02u_%03u"), base,
			now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, i);
		if (CreateDirectory(dir, NULL)) {
			created = TRUE;
			break;
		}
		if (GetLastError() != ERROR_ALREADY_EXISTS) break;
	}
	if (!created) {
		MessageBox(NULL, OEMTEXT("Cannot create panic dump directory."), OEMTEXT("ia32_panic"), MB_OK | MB_ICONWARNING);
		return;
	}

	OEMSPRINTF(path, OEMTEXT("%s\\error.log"), dir);
	fh = file_create(path);
	if (fh != FILEH_INVALID) {
		UINT len = (UINT)strlen(message);
		if (!debugsub_panic_close(fh, file_write(fh, message, len) == len)) ok = FALSE;
	} else ok = FALSE;

	OEMSPRINTF(path, OEMTEXT("%s\\register.log"), dir);
	fh = file_create(path);
	if (fh != FILEH_INVALID) {
		if (!debugsub_panic_close(fh, debugsub_write_ia32_registers(fh))) ok = FALSE;
	} else ok = FALSE;

	OEMSPRINTF(path, OEMTEXT("%s\\memory.bin"), dir);
	if (!debugsub_panic_write_fullmemory(path)) ok = FALSE;

	OEMSPRINTF(notice, OEMTEXT("%s\r\n%s"),
		ok ? OEMTEXT("Panic dump saved:") : OEMTEXT("Panic dump incomplete (one or more files could not be written):"), dir);
	MessageBox(NULL, notice, OEMTEXT("ia32_panic"), MB_OK | (ok ? MB_ICONINFORMATION : MB_ICONWARNING));
}
#endif /* _WIN32 */
#endif /* DEBUGSUB_IA32_H */
