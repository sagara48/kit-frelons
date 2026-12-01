/** Filtre des liens qui ouvrent l'appli de l'extérieur (calc/liens.ts). */
import { filtrerLien } from '@/calc/liens';
import { jetonMicro } from '@/services/jetonMicro';

export function redirectSystemPath({ path }: { path: string; initial: boolean }): string {
  try { return filtrerLien(path, jetonMicro()); } catch { return '/'; }
}
