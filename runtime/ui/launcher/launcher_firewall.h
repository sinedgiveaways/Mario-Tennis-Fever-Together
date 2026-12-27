// The rule of Windows' firewall that lets Jeu en local's packets in (ui/launcher/launcher_firewall.cpp).
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

enum { FW_UNKNOWN, FW_OK, FW_MISSING, FW_ASKING, FW_REFUSED, FW_FAILED };

int firewall_check(void);       // FW_OK, FW_MISSING, or FW_UNKNOWN (not Windows, or the firewall did not answer)
void firewall_allow_start(void);   // asks Windows (its permission prompt) to add the rule, in the background
int firewall_state(void);       // the last check, or FW_ASKING while the prompt is open, FW_REFUSED / FW_FAILED after
int firewall_error(void);       // FW_FAILED's code
int firewall_add_rule_main(void);   // main.c --add-firewall-rule: the elevated process that adds the rule; its exit code

#ifdef __cplusplus
}
#endif
