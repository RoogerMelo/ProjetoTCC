import { supabase } from './supabaseClient';

export async function login(email, senha) {
  const { data, error } = await supabase.auth.signInWithPassword({
    email,
    password: senha,
  });

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function cadastro(email, senha, nome, telefone) {
  const { data, error } = await supabase.auth.signUp({
    email,
    password: senha,
  });

  if (error) {
    throw new Error(error.message);
  }

  const usuario = data.user;

  if (!usuario) {
    return data;
  }

  const { error: usuarioError } = await supabase
    .from('usuarios')
    .upsert({
      id: usuario.id,
      nome,
      email,
      telefone,
      perfil: 'cliente',
    });

  if (usuarioError) {
    throw new Error(usuarioError.message);
  }

  return data;
}

export async function logout() {
  const { error } = await supabase.auth.signOut();

  if (error) {
    throw new Error(error.message);
  }
}

export async function obterUsuarioAtual() {
  const { data, error } = await supabase.auth.getUser();

  if (error) {
    return null;
  }

  return data.user;
}

export async function obterSessaoAtual() {
  const { data, error } = await supabase.auth.getSession();

  if (error) {
    return null;
  }

  return data.session;
}

export async function obterPerfilUsuario() {
  const usuario = await obterUsuarioAtual();

  if (!usuario) {
    return null;
  }

  const { data, error } = await supabase
    .from('usuarios')
    .select('*')
    .eq('id', usuario.id)
    .single();

  if (error) {
    throw new Error(error.message);
  }

  return data;
}

export async function usuarioEhAdmin() {
  const perfil = await obterPerfilUsuario();

  if (!perfil) {
    return false;
  }

  return perfil.perfil === 'admin';
}