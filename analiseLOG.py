import pandas as pd
import matplotlib.pyplot as plt
import matplotlib.patches as mpatches
import numpy as np
import sys
import os
import warnings

# Silencia avisos de depreciação de versões recentes do Matplotlib
warnings.filterwarnings("ignore", category=UserWarning)
warnings.filterwarnings("ignore", category=DeprecationWarning)

# Configuração visual dos gráficos
plt.style.use('seaborn-v0_8-darkgrid' if 'seaborn-v0_8-darkgrid' in plt.style.available else 'default')
plt.rcParams['font.sans-serif'] = 'DejaVu Sans'
plt.rcParams['axes.edgecolor'] = '#cccccc'
plt.rcParams['axes.linewidth'] = 0.8

def analisar_log_edr(caminho_arquivo='../data/LOG.CSV'):
    """
    Lê e gera os gráficos de análise forense do arquivo de log do EDR (Caixa-Preta).
    """
    if not os.path.exists(caminho_arquivo):
        print(f"Erro: O arquivo '{caminho_arquivo}' não foi encontrado.")
        print(f"Diretório atual de execução: {os.getcwd()}")
        return

    print(f"Carregando dados de '{caminho_arquivo}'...")
    try:
        df = pd.read_csv(caminho_arquivo)
    except Exception as e:
        print(f"Erro ao ler o arquivo CSV: {e}")
        return

    if df.empty:
        print("Erro: O arquivo CSV está vazio.")
        return

    # Garante conversão numérica para as colunas cinemáticas
    colunas_numericas = ['Acel_X', 'Acel_Y', 'Acel_Z', 'G_Total', 
                         'Angulo_Lateral', 'Angulo_Frontal', 'Velocidade_KMH']
    for col in colunas_numericas:
        if col in df.columns:
            df[col] = pd.to_numeric(df[col], errors='coerce')

    # Criação do eixo do tempo (em segundos) baseado na amostragem (10 Hz = 0.1s por amostra)
    if 'Milissegundos' in df.columns and not df['Milissegundos'].isnull().all():
        df['Tempo_Seg'] = (df['Milissegundos'] - df['Milissegundos'].iloc[0]) / 1000.0
    else:
        df['Tempo_Seg'] = np.arange(len(df)) * 0.1

    # Criação da figura com 3 subplots empilhados
    fig, (ax1, ax2, ax3) = plt.subplots(3, 1, figsize=(12, 10), sharex=True)
    fig.suptitle('Análise Telemétrica e Forense - EDR Motocicleta', fontsize=16, fontweight='bold', y=0.95)

    # -------------------------------------------------------------------------
    # SUBPLOT 1: Acelerações (Eixos X, Y, Z e Força G Total)
    # -------------------------------------------------------------------------
    ax1.plot(df['Tempo_Seg'], df['Acel_X'], label='Acel. Longitudinal (X)', color='#1f77b4', alpha=0.7, linewidth=1.2)
    ax1.plot(df['Tempo_Seg'], df['Acel_Y'], label='Acel. Lateral (Y)', color='#ff7f0e', alpha=0.7, linewidth=1.2)
    ax1.plot(df['Tempo_Seg'], df['Acel_Z'], label='Acel. Vertical (Z)', color='#2ca02c', alpha=0.7, linewidth=1.2)
    
    if 'G_Total' in df.columns:
        ax1.plot(df['Tempo_Seg'], df['G_Total'], label='Força G Total', color='#d62728', linewidth=2.0)

    ax1.set_ylabel('Aceleração (m/s² / G)', fontsize=11, fontweight='bold')
    ax1.set_title('Dinâmica Inercial & Força G', fontsize=12, loc='left')
    ax1.legend(loc='upper right', frameon=True, facecolor='white', framealpha=0.9)
    ax1.grid(True, linestyle='--', alpha=0.6)

    # -------------------------------------------------------------------------
    # SUBPLOT 2: Ângulos de Inclinação (Roll / Pitch)
    # -------------------------------------------------------------------------
    if 'Angulo_Lateral' in df.columns:
        ax2.plot(df['Tempo_Seg'], df['Angulo_Lateral'], label='Inclinação Lateral (Roll)', color='#9467bd', linewidth=1.8)
    if 'Angulo_Frontal' in df.columns:
        ax2.plot(df['Tempo_Seg'], df['Angulo_Frontal'], label='Inclinação Frontal (Pitch)', color='#8c564b', linewidth=1.8)

    # Limiares críticos de inclinação
    ax2.axhline(y=45, color='orange', linestyle=':', alpha=0.7, label='Limiar Alerta (45°)')
    ax2.axhline(y=-45, color='orange', linestyle=':', alpha=0.7)
    ax2.axhline(y=60, color='red', linestyle='--', alpha=0.8, label='Limiar Queda (60°)')
    ax2.axhline(y=-60, color='red', linestyle='--', alpha=0.8)

    ax2.set_ylabel('Ângulo (Graus °)', fontsize=11, fontweight='bold')
    ax2.set_title('Orientação Espacial & Inclinação', fontsize=12, loc='left')
    ax2.legend(loc='upper right', frameon=True, facecolor='white', framealpha=0.9)
    ax2.grid(True, linestyle='--', alpha=0.6)

    # -------------------------------------------------------------------------
    # SUBPLOT 3: Velocidade GPS (km/h)
    # -------------------------------------------------------------------------
    if 'Velocidade_KMH' in df.columns:
        ax3.plot(df['Tempo_Seg'], df['Velocidade_KMH'], label='Velocidade GPS (km/h)', color='#17becf', linewidth=2.0)
    else:
        ax3.text(0.5, 0.5, 'Dados de Velocidade GPS Indisponíveis', ha='center', va='center', transform=ax3.transAxes)

    ax3.set_xlabel('Tempo Decorrido (segundos)', fontsize=11, fontweight='bold')
    ax3.set_ylabel('Velocidade (km/h)', fontsize=11, fontweight='bold')
    ax3.set_title('Rastreamento de Velocidade', fontsize=12, loc='left')
    ax3.legend(loc='upper right', frameon=True, facecolor='white', framealpha=0.9)
    ax3.grid(True, linestyle='--', alpha=0.6)

    # -------------------------------------------------------------------------
    # DESTACAR ESTADOS DA MÁQUINA DE ESTADOS (FSM) - POR BLOCOS CONTÍNUOS
    # -------------------------------------------------------------------------
    if 'Estado' in df.columns:
        estados_upper = df['Estado'].astype(str).str.upper()
        # Agrupa sequências contínuas do mesmo estado para evitar sobreposição
        blocos = (estados_upper != estados_upper.shift()).cumsum()

        for _, grupo in df.groupby(blocos):
            estado_atual = str(grupo['Estado'].iloc[0]).upper()
            t_ini = grupo['Tempo_Seg'].iloc[0]
            # Estende até o início da próxima amostra para não deixar frestas brancas
            idx_fim = grupo.index[-1]
            t_fim = df['Tempo_Seg'].iloc[idx_fim + 1] if idx_fim + 1 < len(df) else grupo['Tempo_Seg'].iloc[-1]

            if 'ALERTA' in estado_atual:
                for ax in (ax1, ax2, ax3):
                    ax.axvspan(t_ini, t_fim, color='yellow', alpha=0.25, lw=0)
            elif 'ACIDENTE' in estado_atual or 'SINISTRO' in estado_atual:
                for ax in (ax1, ax2, ax3):
                    ax.axvspan(t_ini, t_fim, color='red', alpha=0.30, lw=0)

        patch_alerta = mpatches.Patch(color='yellow', alpha=0.4, label='Estado: ALERTA_TRANSITORIO')
        patch_acidente = mpatches.Patch(color='red', alpha=0.4, label='Estado: ACIDENTE_CONFIRMADO')
        fig.legend(handles=[patch_alerta, patch_acidente], loc='upper center', bbox_to_anchor=(0.5, 0.99), ncol=2, frameon=True)

    plt.tight_layout(rect=[0, 0, 1, 0.93])

    nome_saida = 'grafico_telemetria_edr.png'
    plt.savefig(nome_saida, dpi=300)
    print(f"Gráfico gerado e salvo com sucesso como '{nome_saida}'!")
    plt.show()

if __name__ == '__main__':
    arquivo = sys.argv[1] if len(sys.argv) > 1 else '../data/LOG.CSV'
    analisar_log_edr(arquivo)