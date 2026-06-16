import { BrowserRouter, Routes, Route, Navigate } from 'react-router-dom';

import Login from '../pages/Login';
import Cadastro from '../pages/Cadastro';
import Home from '../pages/Home';
import Localizacoes from '../pages/Localizacoes';
import Armarios from '../pages/Armarios';
import Sessao from '../pages/Sessao';
import Historico from '../pages/Historico';
import Admin from '../pages/Admin';

import AdminArmarios from '../pages/admin/AdminArmarios';
import AdminDispositivos from '../pages/admin/AdminDispositivos';
import AdminSessoes from '../pages/admin/AdminSessoes';
import AdminComandos from '../pages/admin/AdminComandos';
import AdminEventos from '../pages/admin/AdminEventos';

import ProtectedRoute from '../components/ProtectedRoute';
import AdminRoute from '../components/AdminRoute';

function AppRoutes() {
  return (
    <BrowserRouter>
      <Routes>
        <Route path="/" element={<Navigate to="/home" />} />

        <Route path="/login" element={<Login />} />
        <Route path="/cadastro" element={<Cadastro />} />

        <Route
          path="/home"
          element={
            <ProtectedRoute>
              <Home />
            </ProtectedRoute>
          }
        />

        <Route
          path="/localizacoes"
          element={
            <ProtectedRoute>
              <Localizacoes />
            </ProtectedRoute>
          }
        />

        <Route
          path="/localizacoes/:localizacaoId/armarios"
          element={
            <ProtectedRoute>
              <Armarios />
            </ProtectedRoute>
          }
        />

        <Route
          path="/sessao/:sessaoId"
          element={
            <ProtectedRoute>
              <Sessao />
            </ProtectedRoute>
          }
        />

        <Route
          path="/historico"
          element={
            <ProtectedRoute>
              <Historico />
            </ProtectedRoute>
          }
        />

        <Route
          path="/admin"
          element={
            <AdminRoute>
              <Admin />
            </AdminRoute>
          }
        />

        <Route
          path="/admin/armarios"
          element={
            <AdminRoute>
              <AdminArmarios />
            </AdminRoute>
          }
        />

        <Route
          path="/admin/dispositivos"
          element={
            <AdminRoute>
              <AdminDispositivos />
            </AdminRoute>
          }
        />

        <Route
          path="/admin/sessoes"
          element={
            <AdminRoute>
              <AdminSessoes />
            </AdminRoute>
          }
        />

        <Route
          path="/admin/comandos"
          element={
            <AdminRoute>
              <AdminComandos />
            </AdminRoute>
          }
        />

        <Route
          path="/admin/eventos"
          element={
            <AdminRoute>
              <AdminEventos />
            </AdminRoute>
          }
        />
      </Routes>
    </BrowserRouter>
  );
}

export default AppRoutes;