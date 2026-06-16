declare
    v_comando public.comandos%rowtype;
    v_tipo_evento public.tipo_evento;
    v_status_sessao public.status_sessao;
    v_status_armario public.status_armario;
begin
    select *
    into v_comando
    from public.comandos
    where id = p_comando_id
      and dispositivo_id = p_dispositivo_id
    for update;

    if v_comando.id is null then
        raise exception 'Comando não encontrado para este dispositivo.';
    end if;

    if v_comando.status <> 'em_execucao' then
        raise exception 'Comando não está em execução. Status atual: %', v_comando.status;
    end if;

    if v_comando.tipo in ('abrir_para_deposito', 'abrir_para_retirada') then
        v_tipo_evento := 'falha_abertura';
        v_status_sessao := 'aguardando_nova_tentativa';
        v_status_armario := 'erro_temporario';

    elsif v_comando.tipo = 'cadastrar_biometria' then
        v_tipo_evento := 'cadastro_biometria_falha';
        v_status_sessao := 'falha';
        v_status_armario := 'disponivel';

    elsif v_comando.tipo in ('verificar_biometria_inicio', 'verificar_biometria_retirada') then
        v_tipo_evento := 'biometria_invalida';
        v_status_sessao := 'falha';
        v_status_armario := 'disponivel';

    else
        v_tipo_evento := 'comando_falhou';
        v_status_sessao := null;
        v_status_armario := null;
    end if;

    update public.comandos
    set status = 'falhou',
        tentativas = greatest(tentativas, p_tentativas),
        executado_em = now(),
        mensagem_erro = p_mensagem_erro,
        diagnostico = coalesce(p_diagnostico, '{}'::jsonb)
    where id = p_comando_id;

    if v_status_sessao is not null and v_comando.sessao_id is not null then
        update public.sessoes
        set status = v_status_sessao
        where id = v_comando.sessao_id;
    end if;

    if v_status_armario is not null then
        update public.armarios
        set status = v_status_armario,
            ultima_falha_em = now()
        where id = v_comando.armario_id;
    end if;

    insert into public.eventos (
        armario_id,
        usuario_id,
        sessao_id,
        comando_id,
        dispositivo_id,
        tipo,
        descricao,
        origem,
        diagnostico
    )
    values (
        v_comando.armario_id,
        v_comando.usuario_id,
        v_comando.sessao_id,
        v_comando.id,
        v_comando.dispositivo_id,
        v_tipo_evento,
        p_mensagem_erro,
        'esp32',
        jsonb_build_object(
            'tentativas', p_tentativas,
            'tipo_comando', v_comando.tipo,
            'diagnostico', coalesce(p_diagnostico, '{}'::jsonb)
        )
    );

    return jsonb_build_object(
        'ok', false,
        'comando_id', p_comando_id,
        'status_comando', 'falhou',
        'status_sessao', v_status_sessao,
        'status_armario', v_status_armario,
        'tipo_evento', v_tipo_evento
    );
end;
